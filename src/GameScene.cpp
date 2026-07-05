#include "GameScene.h"
#include "GameEntity.h"
#include "ScrollingBackground.h"
#include "Player.h"
#include "AudioPlayer.h"
#include "PixelArt.h"
#include "GameParticle.h"

#include <QTimer>
#include <QPainter>
#include <QDir>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>
#include <QGraphicsView>
#include <QTransform>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

GameScene::GameScene(QObject* parent)
	:QGraphicsScene(parent)
{
	setSceneRect(0, 0, 960, 540);
	// 禁用 BSP 树：跑酷游戏所有物件都在移动，扁平遍历比 BSP 重建更快
	setItemIndexMethod(QGraphicsScene::NoIndex);
	setBackgroundBrush(QBrush(QColor("#1f1e33")));
	m_background = new ScrollingBackground(this, 960, 540, this);

	/* 添加玩家item */
	m_player = new Player();
	addItem(m_player);

	/* 构造计时器（PreciseTimer 确保毫秒级精度，避免画面抖动） */
	m_timer = new QTimer(this);
	m_timer->setTimerType(Qt::PreciseTimer);
	connect(m_timer, &QTimer::timeout, this, &GameScene::tick);

	/* 构造音频播放器 */
	m_audio = new AudioPlayer(this);
	connect(m_audio, &AudioPlayer::positionChanged, this, [this](qint64 ms) {
		m_elapsedMs = ms;
	});
}

bool GameScene::loadChart(const QString& jsonPath, const QString& audioPath) {
	m_spawnQueue.clear();
	m_spawnIndex = 0;
	m_macroQueue.clear();
	m_audioPath = audioPath;

	QFile file(jsonPath);
	if (!file.open(QIODevice::ReadOnly)) {
		qWarning() << "[GameScene] Cannot open JSON:" << jsonPath;
		return false;
	}

	QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
	file.close();

	if (!doc.isObject()) {
		qWarning() << "[GameScene] Invalid JSON format";
		return false;
	}

	QJsonObject root = doc.object();

	// 解析歌曲元数据
	QJsonObject meta = root["metadata"].toObject();
	m_songTitle = meta["title"].toString();
	m_songDurationMs = static_cast<qint64>(meta["duration_sec"].toDouble() * 1000.0);
	if (m_songTitle.isEmpty()) m_songTitle = QFileInfo(jsonPath).baseName();

	// 从文件名提取难度名（如 "Aorist_BASIC_data.json" → "BASIC"）
	m_difficultyName = "BASIC";
	QString fileName = QFileInfo(jsonPath).fileName();
	static const QStringList diffNames = {"REMASTER", "MASTER", "EXPERT", "ADVANCED", "BASIC"};
	for (const QString& d : diffNames) {
		if (fileName.contains("_" + d + "_")) { m_difficultyName = d; break; }
	}

	// 解析 entity_stream
	QJsonArray entities = root["entity_stream"].toArray();
	for (const QJsonValue& val : entities) {
		QJsonObject obj = val.toObject();
		spawnEntry entry;
		entry.timeMs = static_cast<qint64>(obj["time_ms"].toDouble());
		entry.type = obj["type"].toString();
		entry.durationMs = static_cast<qint64>(obj["duration_ms"].toDouble());
		entry.intensity = obj["intensity"].toDouble();
		m_spawnQueue.append(entry);
	}

	// 按时间排序（JSON 已排，但确保正确）
	std::sort(m_spawnQueue.begin(), m_spawnQueue.end(),
		[](const spawnEntry& a, const spawnEntry& b) { return a.timeMs < b.timeMs; });

	// 填补高强度段中的异常空白
	int originalCount = (int)m_spawnQueue.size();
	fillIntensityGaps();

	// 解析 macro_stream（预留）
	QJsonArray macros = root["macro_stream"].toArray();
	for (const QJsonValue& val : macros) {
		QJsonObject obj = val.toObject();
		MacroEntry entry;
		entry.timeMs = static_cast<qint64>(obj["time_ms"].toDouble());
		entry.type = obj["type"].toString();
		entry.durationMs = static_cast<qint64>(obj["duration_ms"].toDouble());
		entry.intensity = obj["intensity"].toDouble();
		m_macroQueue.append(entry);
	}

	qDebug() << "[GameScene] Loaded" << m_spawnQueue.size() << "entities ("
		<< originalCount << "original +" << (m_spawnQueue.size() - originalCount)
		<< "density inserts),"
		<< m_macroQueue.size() << "macro events from" << jsonPath;
	return true;
}

void GameScene::startGame() {
	m_elapsedMs = 0;
	m_spawnIndex = 0;
	m_gameOver = false;
	m_spawnCounter = 0;

	/* 重置计分 */
	m_score = 0;
	m_combo = 0;
	m_maxCombo = 0;
	m_totalHits = 0;
	m_totalMisses = 0;
	m_gemsMissed = 0;

	/* 重置通道控制 */
	m_recentOpposingHeight = 0;
	m_recentOpposingIsGround = true;
	m_recentOpposingTimeMs = -9999;

	/* 重置防重叠追踪 */
	m_lastSpawnMs = -1000;
	m_lastWasGround = true;

	/* #4 #5 #6 重置新功能状态 */
	m_macroIndex = 0;
	m_macroEnergyDropMs = 0;
	m_macroBuildupMs = 0;
	m_macroSilenceMs = 0;
	m_comboGlowMs = 0;
	m_lastMilestoneCombo = 0;
	m_nearMissCooldownMs = 0;
	// 清理浮动文字
	for (auto& ft : m_floatingTexts) {
		if (ft.item) { removeItem(ft.item); delete ft.item; }
	}
	m_floatingTexts.clear();
	// 清理粒子池中仍在场景中的粒子
	for (auto* p : m_particlePool) {
		if (p->scene() == this) removeItem(p);
	}
	m_particlePool.clear();

	/* 重置玩家 HP */
	if (m_player) m_player->resetHP();

	/* 重置死亡动画状态 */
	m_deathAnimMs = 0;
	m_deathAnimActive = false;
	if (m_player) {
		m_player->setVisible(true);
		m_player->setOpacity(1.0);
		m_player->setTransform(QTransform());
	}
	// 复位 view
	if (!views().isEmpty()) views().first()->setTransform(QTransform());

	/* 重连音频结束信号（防止重复连接） */
	disconnect(m_audio, &AudioPlayer::finished, this, nullptr);
	connect(m_audio, &AudioPlayer::finished, this, [this]() {
		if (!m_gameOver) {
			m_gameOver = true;
			m_timer->stop();
			double acc = (m_totalHits + m_totalMisses) > 0
				? 100.0 * m_totalHits / (m_totalHits + m_totalMisses) : 0.0;
			emit gameEnded(m_songTitle, m_difficultyName, m_score, acc,
				m_maxCombo, m_player ? m_player->hp() : 0, true);
		}
	});

	m_countdownMs = COUNTDOWN_TOTAL_MS;
	m_countdownActive = true;
	m_timer->start(TICK_INTERVAL_MS);
	m_audio->load(m_audioPath);
	m_audio->play();
}

void GameScene::pauseGame() {
	m_timer->stop();
	m_audio->pause();
}

void GameScene::resumeGame() {
	m_timer->start(TICK_INTERVAL_MS);

	m_audio->resume();
	// 倒计时续传：如果之前正在倒计时，继续
}

void GameScene::endGame() {
	m_timer->stop();
	m_audio->stop();
	m_gameOver = false;
	m_countdownActive = false;

	/* 重置死亡动画状态 */
	m_deathAnimMs = 0;
	m_deathAnimActive = false;
	if (m_player) {
		m_player->setVisible(true);
		m_player->setOpacity(1.0);
		m_player->setTransform(QTransform());
	}
	if (!views().isEmpty()) views().first()->setTransform(QTransform());

	/* 清理所有游戏实体和粒子（保留背景层和玩家） */
	QList<QGraphicsItem*> trash;
	for (QGraphicsItem* item : items()) {
		// 跳过背景层（zValue < 0）和玩家
		if (item->zValue() < 0) continue;
		if (item == m_player) continue;
		trash.append(item);
	}
	for (QGraphicsItem* item : trash) {
		removeItem(item);
		// #1 粒子回收，非粒子直接 delete
		GameParticle* p = dynamic_cast<GameParticle*>(item);
		if (p) {
			releaseParticle(p);
		} else {
			delete item;
		}
	}

	/* 清理浮动文字 */
	for (auto& ft : m_floatingTexts) {
		if (ft.item) { removeItem(ft.item); delete ft.item; }
	}
	m_floatingTexts.clear();

	/* 清理粒子池 */
	for (auto* p : m_particlePool) {
		if (p->scene() == this) removeItem(p);
		delete p;
	}
	m_particlePool.clear();
}


void GameScene::triggerHit() {
	if (!m_player) return;

	// Player 中心坐标
	qreal px = m_player->pos().x() + 32;
	qreal py = m_player->pos().y() + 32;
	constexpr qreal HIT_RADIUS = 90.0;

	// 找最近的 Hit 类型宝石
	GameEntity* closest = nullptr;
	qreal closestDist = HIT_RADIUS;
	for (QGraphicsItem* item : items()) {
		if (item->zValue() < 0) continue;
		GameEntity* ge = dynamic_cast<GameEntity*>(item);
		if (!ge) continue;
		if (ge->category() != GameEntity::Hit) continue;

		qreal ex = ge->pos().x() + ge->pixmap().width() / 2.0;
		qreal ey = ge->pos().y() + ge->pixmap().height() / 2.0;
		qreal dx = ex - px;
		qreal dy = ey - py;
		qreal dist = std::sqrt(dx * dx + dy * dy);
		if (dist < closestDist) {
			closestDist = dist;
			closest = ge;
		}
	}

	if (closest) {
		qreal ex = closest->pos().x() + closest->pixmap().width() / 2.0;
		qreal ey = closest->pos().y() + closest->pixmap().height() / 2.0;

		/* 第 1 层：36 点密集冲击环（核心击打圈） */
		for (int i = 0; i < 36; i++) {
			double angle = (double)i / 36.0 * 2.0 * 3.14159265;
			qreal vx = std::cos(angle) * 3.0;
			qreal vy = std::sin(angle) * 3.0;
			GameParticle* rp = acquireParticle(ex, ey, vx, vy,  // #1 对象池
				QColor("#FFFFFF"), 350, 3);
			rp->setZValue(11);
			addItem(rp);
		}

		/* 第 2 层：增强金色中心爆发 + 四角大粒子 */
		spawnParticleBurst(ex, ey, QColor("#FFD700"), 20);
		spawnParticleBurst(ex, ey, QColor("#FFFFFF"), 8);
		for (int i = 0; i < 4; i++) {
			double angle = (double)i / 4.0 * 2.0 * 3.14159265 + 0.7854;
			qreal vx = std::cos(angle) * 1.8;
			qreal vy = std::sin(angle) * 1.8;
			GameParticle* cp = acquireParticle(ex, ey, vx, vy,  // #1 对象池
				QColor("#FFFFFF"), 120, 5);
			cp->setZValue(12);
			addItem(cp);
		}

		/* 第 3 层：全屏微闪（冲击感） */
		QGraphicsRectItem* flash = new QGraphicsRectItem(0, 0, 960, 540);
		flash->setBrush(QColor(255, 255, 255, 35));
		flash->setPen(Qt::NoPen);
		flash->setZValue(20);
		addItem(flash);
		QTimer::singleShot(60, this, [this, flash]() {
			removeItem(flash);
			delete flash;
		});

		removeItem(closest);
		delete closest;

		/* 计分：命中 + 连击 */
		m_totalHits++;
		m_combo++;
		m_gemsMissed = 0;  // 重置空挥计数
		if (m_combo > m_maxCombo) m_maxCombo = m_combo;
		int points = 100 * comboMultiplier(m_combo);
		m_score += points;

		/* #6 击中飘字：从宝石位置向上浮动 */
		QString ptsText;
		QColor ptsColor;
		int mult = comboMultiplier(m_combo);
		if (mult >= 4)      { ptsText = QString("+%1 x4").arg(points); ptsColor = QColor("#FF44FF"); }
		else if (mult >= 3) { ptsText = QString("+%1 x3").arg(points); ptsColor = QColor("#FFD700"); }
		else if (mult >= 2) { ptsText = QString("+%1 x2").arg(points); ptsColor = QColor("#00BFFF"); }
		else                { ptsText = QString("+%1").arg(points); ptsColor = QColor("#FFFFFF"); }
		spawnFloatingText(ex, ey - 10, ptsText, ptsColor);

		/* #5 连击里程碑 */
		if (m_combo >= 50 && m_lastMilestoneCombo < 50) {
			// 50 combo: HP 回复 + 金色光晕
			m_lastMilestoneCombo = 50;
			m_comboGlowMs = COMBO_GLOW_DURATION_MS;
			if (m_player && m_player->hp() < 3) m_player->recoverHP(1);
			spawnFloatingText(m_player->pos().x() + 50, m_player->pos().y() - 20,
				"HP+1", QColor("#FF4466"));
		} else if (m_combo >= 25 && m_lastMilestoneCombo < 25) {
			// 25 combo: 光晕
			m_lastMilestoneCombo = 25;
			m_comboGlowMs = COMBO_GLOW_DURATION_MS;
		}
	} else {
		/* 空挥反馈：微小白光闪烁（无惩罚） */
		spawnParticleBurst(px, py, QColor("#AAAAAA"), 2);
	}
	m_player->playHitAnimation();
}

/* 每一帧后执行的游戏内容 */
void GameScene::tick() {
	// 优先使用音频进度，fallback 手动累加
	qint64 audioPos = m_audio->positionMs();
	if (audioPos > 0) {
		m_elapsedMs = audioPos;
	} else {
		m_elapsedMs += TICK_INTERVAL_MS;
	}


	/* ============================================================
	 * 死亡崩毁动画（HP 归零后播放 1.2 秒再弹出结算）
	 * ============================================================ */
	if (m_deathAnimActive) {
		m_deathAnimMs -= TICK_INTERVAL_MS;

		// 玩家崩解粒子爆发（每帧 3 颗红/橙色粒子从玩家位置射出）
		if (m_player) {
			qreal px = m_player->pos().x() + 32;
			qreal py = m_player->pos().y() + 32;
			spawnParticleBurst(px, py, QColor("#FF4422"), 3);
			// 渐隐 + 缩小
			double progress = 1.0 - (double)m_deathAnimMs / DEATH_ANIM_DURATION_MS;
			m_player->setOpacity(1.0 - progress);
			double scale = 1.0 - progress * 0.8;
			m_player->setTransform(QTransform::fromScale(scale, scale));
		}

		// 屏幕震动持续全程
		{
			int intensity = m_deathAnimMs > 600 ? 5 : 3;
			int dx = (rand() % (intensity * 2 + 1)) - intensity;
			int dy = (rand() % (intensity * 2 + 1)) - intensity;
			QList<QGraphicsView*> viewList = views();
			if (!viewList.isEmpty()) {
				viewList.first()->setTransform(QTransform::fromTranslate(dx, dy));
			}
		}

		// 继续推进已有实体/粒子，但不生成新实体
		advance();
		// 清理飞出屏幕的实体/粒子
		QList<QGraphicsItem*> trash;
		for (QGraphicsItem* item : items()) {
			if (item->zValue() < 0) continue;
			GameParticle* p = dynamic_cast<GameParticle*>(item);
			if (p && p->isDead()) trash.append(item);
			else {
				QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(item);
				if (pixItem && item->pos().x() + pixItem->pixmap().width() < 0)
					trash.append(item);
			}
		}
		for (QGraphicsItem* item : trash) {
			removeItem(item);
			GameParticle* p = dynamic_cast<GameParticle*>(item);
			if (p) { releaseParticle(p); } else { delete item; }
		}

		if (m_deathAnimMs <= 0) {
			m_deathAnimMs = 0;
			m_deathAnimActive = false;
			m_timer->stop();
			// 复位 view transform
			if (!views().isEmpty())
				views().first()->setTransform(QTransform());
			double acc = (m_totalHits + m_totalMisses) > 0
				? 100.0 * m_totalHits / (m_totalHits + m_totalMisses) : 0.0;
			emit gameEnded(m_songTitle, m_difficultyName, m_score, acc,
				m_maxCombo, 0, false);
		}
		return;  // 死亡动画期间跳过所有正常逻辑
	}


	/* 倒计时递减（倒计时期间实体不生成） */
	if (m_countdownActive) {
		m_countdownMs -= TICK_INTERVAL_MS;
		if (m_countdownMs <= 0) {
			m_countdownMs = 0;
			m_countdownActive = false;
		}
	}

	/* 背景移动 */
	m_background->advance();

	/* 生成对应时间的实体（倒计时期间跳过） */
	if (!m_countdownActive) {
	while (m_spawnIndex < m_spawnQueue.size()) {
		const spawnEntry& entry = m_spawnQueue[m_spawnIndex];
		/* 判定是否轮到当前实体生成 */
		if (entry.timeMs - m_elapsedMs > SPAWN_LOOKAHEAD_MS) break;
			/* 防重叠：记录上次生成信息 */
			// 使用成员变量 m_m_lastSpawnMs / m_m_lastWasGround（在 startGame() 中重置）

		/* === 击打型宝石（约 20% 概率） === */
		if (shouldBeHitGem(entry.type)) {
			QColor gemColor = randomHitGemColor();
			GemShape shape = static_cast<GemShape>(rand() % static_cast<int>(GemShape::Count));
			int gemScale = 4 + rand() % 3;
			QPixmap gemPixmap = getCachedGemPixmap(gemColor, shape, gemScale);  // #3 缓存复用

			// 屏幕中央区域随机 Y（避免与三角重叠）
			qreal safeTop = 80.0;
			qreal safeBottom = 460.0;
			if (m_lastWasGround && qAbs(entry.timeMs - m_lastSpawnMs) < 300) safeBottom = 380.0;
			if (!m_lastWasGround && qAbs(entry.timeMs - m_lastSpawnMs) < 300) safeTop = 160.0;
			qreal range = safeBottom - safeTop;
			if (range < 100) range = 200;
			qreal gemY = safeTop + (rand() % (int)range);
			GameEntity* gem = new GameEntity(entry.type, gemPixmap,
				gemY, gemY, 0, GameEntity::Hit);
			addItem(gem);

			// 宝石生成粒子（亮白/金色）
			qreal burstX = gem->pos().x() + gemPixmap.width() / 2.0;
			qreal burstY = gem->pos().y() + gemPixmap.height() / 2.0;
			spawnParticleBurst(burstX, burstY, QColor("#FFFFFF"), 4);

			m_spawnIndex++;
			continue;
		}

		/* === 避让型三角障碍物 === */
		/* 决定障碍物方向（地面/天花板） */
		bool onGround = isGroundType(entry.type);

		/* 同批检测：当前 timeMs 是否有对立三角同时出现（尖对尖） */
		bool hasOpposingInBatch = false;
		for (int peek = m_spawnIndex + 1; peek < m_spawnQueue.size(); peek++) {
			if (m_spawnQueue[peek].timeMs != entry.timeMs) break;
			if (shouldBeHitGem(m_spawnQueue[peek].type)) continue;
			if (isGroundType(m_spawnQueue[peek].type) != onGround) {
				hasOpposingInBatch = true;
				break;
			}
		}

		/* 根据类型和强度计算三角参数 */
		QColor color = colorForType(entry.type, entry.intensity);
		int baseW, triH;
		getTriangleParams(entry.type, entry.intensity, baseW, triH);

		/* 三角变种选择（全部在三角体系内） */
		double skewVal = 0.0;
		int variantRoll = rand() % 100;
		if (variantRoll < 55) {
			// 55% 标准等腰 — 不变
		} else if (variantRoll < 75) {
			// 20% 宽扁三角：底边加宽、高度压低
			baseW = static_cast<int>(baseW * 1.30);
			triH  = static_cast<int>(triH  * 0.75);
		} else if (variantRoll < 95) {
			// 20% 瘦长三角：底边收窄、高度拉长
			baseW = static_cast<int>(baseW * 0.75);
			triH  = static_cast<int>(triH  * 1.30);
		} else {
			// 5% 偏斜三角：顶点侧移
			skewVal = (rand() % 2 == 0) ? 0.22 : -0.22;
		}
		// 钳位到合法范围（含安全通道约束）
		if (baseW < 6)  baseW = 6;
		if (baseW > 47) baseW = 47;
		if (triH  < 6)  triH  = 6;
		if (triH  > 47) triH  = 47;

		/* 同批尖对尖强制缩小：确保通道 ≥ MIN_CHANNEL_WIDTH */
		if (hasOpposingInBatch) {
			// 安全通道：上下三角总共不能超过 540-MIN_CHANNEL_WIDTH
			int maxSafePxH = 540 - MIN_CHANNEL_WIDTH;  // 单三角最大像素高度
			int maxSafeTriH = (int)((double)maxSafePxH / 288.0 * 48.0);
			if (triH > maxSafeTriH) triH = maxSafeTriH;
		}

		/* 安全通道：对立三角间距检查 */
		int maxPxH = (int)((double)triH / 48.0 * 288.0);  // 三角实际像素高度
		if (m_recentOpposingHeight > 0 && m_recentOpposingIsGround != onGround
			&& qAbs(entry.timeMs - m_recentOpposingTimeMs) < 600) {
			int gap = 540 - maxPxH - m_recentOpposingHeight;
			if (gap < MIN_CHANNEL_WIDTH) {
				int excess = MIN_CHANNEL_WIDTH - gap;
				int reduce = excess / 2 + 1;
				int newTriH = triH - (int)((double)reduce / 288.0 * 48.0);
				if (newTriH >= 6) triH = newTriH;
			}
		}
		if (onGround)
			m_recentOpposingHeight = maxPxH;
		m_recentOpposingIsGround = onGround;
		m_recentOpposingTimeMs = entry.timeMs;

		/* 生成像素三角图 */
		bool useSciFi = true;  // 全部使用科技风三角
			QPixmap pixmap;
			if (useSciFi) {
				QColor neon = sciFiNeonColor(entry.type);
				QColor core = sciFiCoreColor(entry.type);
				pixmap = makePixelTriangleSciFi(baseW, triH, neon, core, onGround, 6, skewVal);
			} else {
				pixmap = makePixelTriangle(baseW, triH, color, onGround, 6, skewVal);
			}

		/* 位置与生长参数 */
			qreal targetY, anchorY;
			int pixH = pixmap.height();
			if (onGround) {
				anchorY = 540.0;            // 从地面下方开始
				targetY = 540.0 - pixH;     // pixmap 底部贴地面
			} else {
				anchorY = -(qreal)pixH;     // 从屏幕上方外开始
				targetY = 0.0;              // 贴死天花板（pixmap 顶部对齐 y=0）
			}

		/* 生长时长: 高强度→快速(200ms)  低强度→从容(400ms) */
		int growthMs = static_cast<int>(400 - entry.intensity * 200);
		if (growthMs < 150) growthMs = 150;

		GameEntity* entity = new GameEntity(entry.type, pixmap,
			targetY, anchorY, growthMs, GameEntity::Dodge);
			if (useSciFi) {
				entity->setSciFiTrail(sciFiNeonColor(entry.type));
			}
			entity->setTriGeometry(baseW, triH, onGround, 6);

		/* 防重叠：同方位连续实体加随机X偏移 */
		if (qAbs(entry.timeMs - m_lastSpawnMs) < 50 && onGround == m_lastWasGround) {
			qreal offsetX = (rand() % 30) - 15.0;
			entity->moveBy(offsetX, 0);
		}
		m_lastSpawnMs = entry.timeMs;
		m_lastWasGround = onGround;

		addItem(entity);

		/* 障碍物生成时爆发闪光粒子 */
		qreal burstX = entity->pos().x() + pixmap.width() / 2.0;
		qreal burstY = entity->pos().y() + pixmap.height() / 2.0;
		spawnParticleBurst(burstX, burstY, color.lighter(150), 6 + static_cast<int>(entry.intensity * 6));

		m_spawnIndex++;
	}
	} // if (!m_countdownActive)

	/* 推进已生成的所有实体 */
	advance();

	/* 碰撞检测 */
	if (!m_countdownActive && !m_gameOver)
		checkCollisions();

	/* 游戏结束检测 */
	if (!m_gameOver)
		checkGameOver();

	/* 屏幕震动效果 */
	if (m_shakeMs > 0) {
		m_shakeMs -= TICK_INTERVAL_MS;
		QList<QGraphicsView*> viewList = views();
		if (!viewList.isEmpty()) {
			QGraphicsView* view = viewList.first();
			int intensity = m_shakeMs > 100 ? 4 : 2;
			int dx = (rand() % (intensity * 2 + 1)) - intensity;
			int dy = (rand() % (intensity * 2 + 1)) - intensity;
			view->setTransform(QTransform::fromTranslate(dx, dy));
			if (m_shakeMs <= 0) {
				view->setTransform(QTransform());  // 震动结束，复位
			}
		}
	}

	/* 科技风三角拖尾粒子 */
	for (QGraphicsItem* item : items()) {
		if (item->zValue() < 0) continue;
		GameEntity* ge = dynamic_cast<GameEntity*>(item);
		if (!ge || !ge->isSciFi()) continue;
		if (ge->consumeTrailTimer() > 0) {
			qreal tx = ge->pos().x() + ge->pixmap().width();
			qreal ty = ge->pos().y() + ge->pixmap().height() / 2.0;
			GameParticle* tp = acquireParticle(tx, ty,
				-1.0 - (rand() % 100) / 100.0,
				(rand() % 200 - 100) / 100.0,
				ge->trailColor(), 200 + rand() % 150, 2 + rand() % 3);
			tp->setZValue(4);
			addItem(tp);
		}
	}

	/* 玩家移动拖尾粒子 */
	if (m_player->isMoving()) {
		qreal px = m_player->pos().x() + 32;  // 玩家中心 X（64px 图）
		qreal py = m_player->pos().y() + 32;  // 玩家中心 Y
		// 粒子向反方向飘散
		qreal tvx = -1.5 - (rand() % 100) / 100.0;  // 向左 1.5~2.5
		qreal tvy = -m_player->direction() * (1.0 + (rand() % 100) / 100.0); // 反方向
		GameParticle* tp = acquireParticle(px, py, tvx, tvy,
			QColor("#AADDFF"), 250 + rand() % 200, 2 + rand() % 3);  // #1 对象池
		tp->setZValue(5); // 在实体下层
		addItem(tp);
	}

	/* 清理飞出屏幕和已死亡的实体/粒子 */
	QList<QGraphicsItem*> trash;
	for (QGraphicsItem* item : items()) {
		if (item->zValue() < 0) continue;  // 跳过背景层
		bool removed = false;
		// 实体飞出左边界：右边缘完全离开屏幕才算消失
		QGraphicsPixmapItem* pixItem = dynamic_cast<QGraphicsPixmapItem*>(item);
		if (pixItem) {
			qreal rightEdge = item->pos().x() + pixItem->pixmap().width();
			if (rightEdge < 0) {
				// Hit型宝石飞过屏幕未被击中 → 计为漏掉
				GameEntity* ge = dynamic_cast<GameEntity*>(item);
				if (ge && ge->category() == GameEntity::Hit) {
					m_gemsMissed++;
					m_totalMisses++;
					m_combo = 0;
					if (m_gemsMissed >= MISSES_TO_DAMAGE) {
						m_gemsMissed = 0;
						if (m_player && !m_player->isInvincible()) {
							m_player->takeDamage();
							m_player->applyKnockback(-1);
							checkGameOver();
						}
					}
				}
				trash.append(item);
				removed = true;
			}
		}
		// 粒子生命结束
		if (!removed) {
			GameParticle* p = dynamic_cast<GameParticle*>(item);
			if (p && p->isDead())
				trash.append(item);
		}
	}
	for (QGraphicsItem* item : trash) {
		removeItem(item);
		// #1 粒子对象池：粒子回收复用，非粒子实体直接 delete
		GameParticle* p = dynamic_cast<GameParticle*>(item);
		if (p) {
			releaseParticle(p);
		} else {
			delete item;
		}
	}

	/* #6 更新浮动文字 */
	updateFloatingTexts();

	/* #4 处理 macro_stream 事件 */
	if (!m_countdownActive && !m_gameOver)
		processMacroEvents();

	/* #12 近身闪避粒子 */
	if (!m_countdownActive && !m_gameOver)
		checkNearMisses();

	/* #5 连击光晕递减 */
	if (m_comboGlowMs > 0) {
		m_comboGlowMs -= TICK_INTERVAL_MS;
		if (m_comboGlowMs < 0) m_comboGlowMs = 0;
	}

	/* #4 macro 特效递减 */
	if (m_macroEnergyDropMs > 0) {
		m_macroEnergyDropMs -= TICK_INTERVAL_MS;
		if (m_macroEnergyDropMs < 0) m_macroEnergyDropMs = 0;
	}
	if (m_macroBuildupMs > 0) {
		m_macroBuildupMs -= TICK_INTERVAL_MS;
		if (m_macroBuildupMs < 0) m_macroBuildupMs = 0;
	}
	if (m_macroSilenceMs > 0) {
		m_macroSilenceMs -= TICK_INTERVAL_MS;
		if (m_macroSilenceMs < 0) m_macroSilenceMs = 0;
	}

	/* #12 近身闪避冷却递减 */
	if (m_nearMissCooldownMs > 0) {
		m_nearMissCooldownMs -= TICK_INTERVAL_MS;
		if (m_nearMissCooldownMs < 0) m_nearMissCooldownMs = 0;
	}
}

Player* GameScene::get_player() {
	return m_player;
}

/* #8 音量控制 */
void GameScene::setVolume(float volume) {
	if (m_audio) m_audio->setVolume(volume);
}

/* === 类型 + 强度 → 颜色映射 === */
QColor GameScene::colorForType(const QString& type, double intensity) {
	QColor base;
	if (type == "onset_kick")      base = QColor("#CC4444");  // 红
	else if (type == "hold_bass")  base = QColor("#CC6644");  // 橙
	else if (type == "onset_snare") base = QColor("#44CC44");  // 绿
	else if (type == "onset_hihat") base = QColor("#CCCC44");  // 黄
	else if (type == "onset_crash") base = QColor("#CC44CC");  // 紫
	else if (type == "hold_melody") base = QColor("#44CCCC");  // 青
	else                            base = QColor("#888888");  // 灰

	// 强度分三档影响亮度
	if (intensity < 0.4)
		return base.darker(130);       // 低强度：暗色
	else if (intensity > 0.7)
		return base.lighter(120);      // 高强度：亮色
	else
		return base;                    // 中强度：标准色
}

/* === 类型 + 强度 → 三角底宽和高度 === */
void GameScene::getTriangleParams(const QString& type, double intensity, int& baseW, int& height) {
	// 基准参数（48×48 网格内，加大尺寸构建折线通道）
	if (type == "onset_kick")      { baseW = 36; height = 28; }
	else if (type == "hold_bass")  { baseW = 38; height = 26; }
	else if (type == "onset_snare"){ baseW = 34; height = 40; }
	else if (type == "onset_hihat"){ baseW = 30; height = 36; }
	else if (type == "onset_crash"){ baseW = 40; height = 40; }
	else if (type == "hold_melody"){ baseW = 34; height = 34; }
	else                           { baseW = 20; height = 20; }

	// 强度修正：高强度→更大 低强度→更小，整体放大 1.2 倍
	double mod = (0.7 + intensity * 0.6) * 1.2; // 0.84 ~ 1.56
	baseW  = static_cast<int>(baseW * mod);
	height = static_cast<int>(height * mod);

	// 钳位到合法范围（48×48 网格）
	if (baseW  < 4)  baseW  = 4;
	if (baseW  > 47) baseW  = 47;
	if (height < 4)  height = 4;
	if (height > 47) height = 47;
}

/* ============================================================
 * 填补高强度段空白（loadChart 后处理）
 * 只在密度高处填充异常空白，natural rest（intro/outro）保留
 * ============================================================ */
void GameScene::fillIntensityGaps() {
	if (m_spawnQueue.size() < 3) return;

	constexpr qint64 WINDOW_MS = 2000;       // 密度检测窗口
	constexpr qint64 MIN_GAP_MS = 400;       // 小于此值不算"空白"
	constexpr qint64 MAX_GAP_MS = 3000;      // 超过此值视为自然休息，不填
	constexpr double DENSE_THRESHOLD = 0.4;   // 密度高于此值才算高强度段
	constexpr double FULL_DENSITY = 26.0;     // 满密度参考（200BPM 16分 = 26个/2000ms）

	// 收集需要填充的空白区间
	struct GapInfo {
		qint64 gapMs;
		qint64 startMs;
		double density;
	};
	QVector<GapInfo> gapsToFill;

	for (int i = 1; i < m_spawnQueue.size(); i++) {
		qint64 gap = m_spawnQueue[i].timeMs - m_spawnQueue[i - 1].timeMs;
		if (gap < MIN_GAP_MS || gap > MAX_GAP_MS) continue;

		// 计算空白中点周围的局部密度
		qint64 midTime = (m_spawnQueue[i - 1].timeMs + m_spawnQueue[i].timeMs) / 2;
		int countInWindow = 0;
		for (int j = 0; j < m_spawnQueue.size(); j++) {
			if (qAbs(m_spawnQueue[j].timeMs - midTime) < WINDOW_MS)
				countInWindow++;
		}
		double density = countInWindow / FULL_DENSITY;

		if (density >= DENSE_THRESHOLD) {
			gapsToFill.append({ gap, m_spawnQueue[i - 1].timeMs, density });
		}
	}

	// 在检测到的空白中插入填充物件
	QVector<spawnEntry> extras;
	for (const GapInfo& g : gapsToFill) {
		// 约每 200ms 插入一个，最多 4 个
		int n = qMin(static_cast<int>(g.gapMs / 200), 4);
		for (int j = 0; j < n; j++) {
			qint64 t = g.startMs + g.gapMs * (j + 1) / (n + 1);

			// 确保不靠已有实体太近
			bool tooClose = false;
			for (int k = 0; k < m_spawnQueue.size(); k++) {
				if (qAbs(t - m_spawnQueue[k].timeMs) < 50) {
					tooClose = true; break;
				}
			}
			if (tooClose) continue;

			spawnEntry e;
			e.timeMs = t;
			e.durationMs = 0;
			e.intensity = 0.25 + g.density * 0.3;  // 0.37~0.55，小型物件

			// 50% 小型三角 + 50% K tap 宝石
			if (rand() % 2 == 0) {
				e.type = (rand() % 2 == 0) ? "onset_snare" : "onset_hihat";
			} else {
				e.type = "hold_melody";  // hold_melody 有 30% 概率变宝石
			}
			extras.append(e);
		}
	}

	m_spawnQueue.append(extras);
	std::sort(m_spawnQueue.begin(), m_spawnQueue.end(),
		[](const spawnEntry& a, const spawnEntry& b) { return a.timeMs < b.timeMs; });
}

/* === 地面 / 天花板归属（带交替逻辑） === */
bool GameScene::isGroundType(const QString& type) {
	// 重型声音偏向地面，轻亮声音偏向天花板
		if (type == "onset_kick" || type == "hold_bass")
		return true;
	if (type == "onset_crash" || type == "hold_melody")
		return false;

	// snare 和 hihat：偏向随机，15% 概率打破交替模式，避免尖对尖
	m_spawnCounter++;
	if (type == "onset_hihat") {
		// hihat 偏天花板方向，但留了 15% 的随机翻转
		bool normal = (m_spawnCounter % 2 == 0) ? false : true;  // 交替→天花板
		if (rand() % 100 < 15) return !normal;  // 偶尔反转到地面
		return normal;
	}
	if (type == "onset_snare") {
		// snare 偏地面方向，但留了 15% 的随机翻转
		bool normal = (m_spawnCounter % 2 == 0) ? true : false;  // 交替→地面
		if (rand() % 100 < 15) return !normal;  // 偶尔反转到天花板
		return normal;
	}
	// 兜底：不改动
	return (m_spawnCounter % 2 == 0);
}

/* === 粒子爆发（障碍物生成闪光） === */
void GameScene::spawnParticleBurst(qreal x, qreal y, const QColor& color, int count) {
	for (int i = 0; i < count; i++) {
		// 随机速度（向四周散开）
		double angle = (double)(i) / count * 2.0 * 3.14159265;
		// 加一些随机偏移避免完美圆形
		double speed = 1.0 + (rand() % 100) / 50.0; // 1 ~ 3 px/frame
		qreal vx = static_cast<qreal>(std::cos(angle) * speed);
		qreal vy = static_cast<qreal>(std::sin(angle) * speed);

		int lifeMs = 300 + rand() % 400;  // 300~700ms
		int size = 2 + rand() % 4;        // 2~5px

		GameParticle* p = acquireParticle(x, y, vx, vy, color, lifeMs, size);  // #1 对象池
		addItem(p);
	}
}

/* === 击打型宝石概率判定 === */
bool GameScene::shouldBeHitGem(const QString& type) {
	// 轻亮的声音更容易变成宝石
	int chance = 0;
	if (type == "onset_hihat")    chance = 40;  // 40%
	else if (type == "onset_snare") chance = 20;  // 20%
	else if (type == "hold_melody") chance = 30;  // 30%
	else if (type == "onset_crash") chance = 15;  // 15%
	else                          chance = 5;    // 重型声音很少变宝石

	return (rand() % 100) < chance;
}

/* === 随机宝石颜色 === */
QColor GameScene::randomHitGemColor() {
	static const QColor colors[] = {
		QColor("#FFD700"),  // 金色
		QColor("#FF69B4"),  // 亮粉
		QColor("#00BFFF"),  // 电蓝
		QColor("#7BFF4A"),  // 荧光绿
		QColor("#FF8C00"),  // 深橙
	};
	int idx = rand() % 5;
	return colors[idx];
}

/* ============================================================
 * 绘制背景（含倒计时像素数字）
 * ============================================================ */
void GameScene::drawBackground(QPainter* painter, const QRectF& rect) {
	// 先绘制默认背景
	QGraphicsScene::drawBackground(painter, rect);

	if (!m_countdownActive) return;

	// 倒计时秒数 = ceil(m_countdownMs / 1000.0)
	int sec = (m_countdownMs + 999) / 1000;
	int cx = 480;  // 屏幕中心 X
	int cy = 270;  // 屏幕中心 Y

	// 计算透明度（淡入淡出效果）
	int alpha = 200;
	int remInSec = m_countdownMs % 1000;
	if (remInSec < 150) {
		// 快切换时淡出
		alpha = remInSec * 200 / 150;
	}
	if (m_countdownMs < 300) {
		// 最后 0.3 秒整体淡出
		alpha = alpha * m_countdownMs / 300;
	}

	if (sec >= 1 && sec <= 3) {
		drawPixelNumber(painter, sec, cx, cy, 8, alpha);
	} else if (sec == 0) {
		// "GO!" — 用文字
		painter->save();
		QFont font("Press Start 2P", 28);
		painter->setFont(font);
		QColor goColor("#FFD700");
		goColor.setAlpha(alpha);
		painter->setPen(goColor);
		painter->drawText(QRectF(cx - 80, cy - 40, 160, 80), Qt::AlignCenter, "GO!");
		painter->restore();
	}
}

/* ============================================================
 * 像素数字渲染（5×3 网格，每个像素点放大 size 倍）
 * ============================================================ */
void GameScene::drawPixelNumber(QPainter* p, int num, int cx, int cy, int size, int alpha) {
	// 5×3 像素数字定义（标准七段式简化版）
	// 每个数字用一个 15-bit 的位图表示 (3宽 × 5高)
	static const uint16_t digits[10] = {
		0b111101101101111, // 0
		0b001001001001001, // 1
		0b111001111100111, // 2
		0b111001111001111, // 3
		0b101101111001001, // 4
		0b111100111001111, // 5
		0b111100111101111, // 6
		0b111001001001001, // 7
		0b111101111101111, // 8
		0b111101111001111, // 9
	};

	if (num < 0 || num > 9) return;
	uint16_t bits = digits[num];

	QColor color("#FF6B35");  // 橙色
	color.setAlpha(alpha);
	p->setPen(Qt::NoPen);
	p->setBrush(color);

	int startX = cx - (3 * size) / 2;
	int startY = cy - (5 * size) / 2;

	for (int row = 0; row < 5; row++) {
		for (int col = 0; col < 3; col++) {
			int bitPos = row * 3 + col;
			if (bits & (1 << (14 - bitPos))) {
				p->fillRect(startX + col * size, startY + row * size, size, size, color);
			}
		}
	}
}


/* ============================================================
 * 连击倍率
 * ============================================================ */
int GameScene::comboMultiplier(int combo) {
	if (combo >= 50) return 4;
	if (combo >= 25) return 3;
	if (combo >= 10) return 2;
	return 1;
}

/* ============================================================
 * 碰撞检测：玩家 vs Dodge 三角
 * ============================================================ */
void GameScene::checkCollisions() {
	if (!m_player || m_player->isInvincible()) return;

	// 玩家碰撞盒（64x64 缩小一圈宽容判定）
	QRectF playerBox(m_player->pos().x() + 10, m_player->pos().y() + 10, 44, 44);
	// 转成多边形用于精确相交检测
	QPolygonF playerPoly;
	playerPoly << playerBox.topLeft() << playerBox.topRight()
	           << playerBox.bottomRight() << playerBox.bottomLeft();

	for (QGraphicsItem* item : items()) {
		if (item->zValue() < 0) continue;
		GameEntity* ge = dynamic_cast<GameEntity*>(item);
		if (!ge) continue;
		if (ge->category() != GameEntity::Dodge) continue;

		// 先用包围盒快速剔除
		QPolygonF triPoly = ge->triPolygon();
		if (!playerBox.intersects(triPoly.boundingRect())) continue;

		// 精确多边形相交检测
		QPolygonF intersection = triPoly.intersected(playerPoly);
		if (!intersection.isEmpty()) {
			m_player->takeDamage();
			// 弹开玩家：远离三角方向（地面三角尖朝上→向上弹，天花板三角尖朝下→向下弹）
			int bounceDir = ge->isPointingUp() ? -1 : 1;
			m_player->applyKnockback(bounceDir);
			// 全屏震动
			m_shakeMs = SHAKE_DURATION_MS;
			// 碰撞粒子爆发（三角边缘）
			qreal cx = playerBox.center().x();
			qreal cy = playerBox.center().y();
			spawnParticleBurst(cx, cy, QColor("#FF4444"), 18);
			// 连击中断
			m_combo = 0;
			// 三角保留不消失，只加红色闪烁
			return;  // 同一帧只扣一次血
		}
	}
}

/* ============================================================
 * 游戏结束检测
 * ============================================================ */
void GameScene::checkGameOver() {
	if (m_gameOver) return;
	if (m_player && m_player->hp() <= 0) {
		m_gameOver = true;
		m_deathAnimActive = true;
		m_deathAnimMs = DEATH_ANIM_DURATION_MS;
		m_audio->stop();  // 立即停音频，死亡动画不需要音乐
		// 不停止 timer，不 emit gameEnded — 动画结束后再处理
	}
}

/* ============================================================
 * 像素爱心图标（8x8 网格）
 * ============================================================ */
QPixmap GameScene::makeHeartIcon(bool filled, int scale) {
	constexpr int G = 8;
	constexpr QRgb T = 0x00000000;
	QRgb F = filled ? 0xFFFF3355 : 0xFF444466;  // 红心 / 暗灰空心

	// 8x8 爱心像素定义 (6 rows x 8 cols, 其余行透明)
	static const int heartData[6][8] = {
		{0, 1, 1, 0, 0, 1, 1, 0},
		{1, 1, 1, 1, 1, 1, 1, 1},
		{1, 1, 1, 1, 1, 1, 1, 1},
		{0, 1, 1, 1, 1, 1, 1, 0},
		{0, 0, 1, 1, 1, 1, 0, 0},
		{0, 0, 0, 1, 1, 0, 0, 0},
	};

	std::vector<std::vector<QRgb>> grid(G, std::vector<QRgb>(G, T));
	for (int r = 0; r < G; r++) {
		for (int c = 0; c < G; c++) {
			if (r < 6 && heartData[r][c] == 1)
				grid[r][c] = F;
		}
	}

	// Render manually (avoid include dependency)
	QPixmap pixmap(G * scale, G * scale);
	pixmap.fill(Qt::transparent);
	QPainter p(&pixmap);
	for (int r = 0; r < G; r++) {
		for (int c = 0; c < G; c++) {
			if (qAlpha(grid[r][c]) == 0) continue;
			p.fillRect(c * scale, r * scale, scale, scale, QColor(grid[r][c]));
		}
	}
	p.end();
	return pixmap;
}

/* ============================================================
 * 绘制 HP 心形 + 连击 HUD
 * ============================================================ */
void GameScene::drawHP(QPainter* painter) {
	if (!m_player) return;
	int hp = m_player->hp();
	int maxHp = m_player->maxHp();

	QPixmap fullHeart = makeHeartIcon(true, 2);   // 8*2 = 16x16
	QPixmap emptyHeart = makeHeartIcon(false, 2);

	int startX = 12;
	int startY = 10;
	int spacing = 20;

	for (int i = 0; i < maxHp; i++) {
		const QPixmap& icon = (i < hp) ? fullHeart : emptyHeart;
		painter->drawPixmap(startX + i * spacing, startY, icon);
	}

	// 连击数显示
	if (m_combo >= 5) {
		painter->save();
		QFont font("Press Start 2P", 11);
		painter->setFont(font);
		painter->setPen(QColor("#FFD700"));
		QString comboText = QString("%1 COMBO").arg(m_combo);
		painter->drawText(QRectF(700, 8, 250, 30), Qt::AlignRight, comboText);
		painter->restore();
	}
}

/* ============================================================
 * 前景绘制（HP + 连击 HUD）
 * ============================================================ */
void GameScene::drawForeground(QPainter* painter, const QRectF& rect) {
	QGraphicsScene::drawForeground(painter, rect);
	drawHP(painter);

	/* #7 歌曲进度条（顶部细线） */
	if (m_songDurationMs > 0 && !m_countdownActive) {
		double progress = (double)m_elapsedMs / m_songDurationMs;
		if (progress > 1.0) progress = 1.0;
		if (progress < 0.0) progress = 0.0;
		int barW = (int)(960.0 * progress);
		// 渐变色：绿→黄→红
		QColor barColor;
		if (progress < 0.6)
			barColor = QColor(
				(int)(progress / 0.6 * 255),
				180 + (int)(progress / 0.6 * 75),
				50);
		else
			barColor = QColor(255,
				255 - (int)((progress - 0.6) / 0.4 * 200),
				50);
		painter->fillRect(0, 0, barW, 3, barColor);
		// 进度条余量
		painter->fillRect(barW, 0, 960 - barW, 3, QColor(40, 40, 60, 120));
	}

	/* #4 energy_drop 闪白覆盖 */
	if (m_macroEnergyDropMs > 0) {
		double alphaFactor = (double)m_macroEnergyDropMs / MACRO_FLASH_MS;
		int alpha = (int)(alphaFactor * 60);
		painter->fillRect(rect, QColor(255, 255, 255, alpha));
	}

	/* #4 silence_gap 暗化覆盖 */
	if (m_macroSilenceMs > 0) {
		double alphaFactor = (double)m_macroSilenceMs / MACRO_SILENCE_MS;
		int alpha = (int)((1.0 - alphaFactor) * 80);
		painter->fillRect(rect, QColor(0, 0, 0, alpha));
	}

	/* #4 energy_buildup 边缘发光 */
	if (m_macroBuildupMs > 0) {
		double alphaFactor = (double)m_macroBuildupMs / MACRO_BUILDUP_MS;
		int alpha = (int)(alphaFactor * 50);
		QColor glowC(255, 200, 100, alpha);
		painter->fillRect(0, 0, 960, 4, glowC);
		painter->fillRect(0, 536, 960, 4, glowC);
	}

	/* #5 连击里程碑金色边框光晕 */
	if (m_comboGlowMs > 0) {
		double alphaFactor = (double)m_comboGlowMs / COMBO_GLOW_DURATION_MS;
		int alpha = (int)(alphaFactor * 80);
		QColor glowC(255, 215, 0, alpha);
		// 四边光晕
		painter->fillRect(0, 0, 960, 5, glowC);
		painter->fillRect(0, 535, 960, 5, glowC);
		painter->fillRect(0, 0, 5, 540, glowC);
		painter->fillRect(955, 0, 5, 540, glowC);
	}

	/* 死亡动画红色闪屏覆盖 */
	if (m_deathAnimActive) {
		double progress = 1.0 - (double)m_deathAnimMs / DEATH_ANIM_DURATION_MS;
		// 前一半渐强，后一半衰减
		double alphaFactor = (progress < 0.5) ? (progress * 2.0) : ((1.0 - progress) * 2.0);
		int alpha = static_cast<int>(alphaFactor * 120);
		painter->fillRect(rect, QColor(255, 20, 20, alpha));
	}
}

/* ============================================================
 * #6 浮动文字：生成 + 更新
 * ============================================================ */
void GameScene::spawnFloatingText(qreal x, qreal y, const QString& text, const QColor& color) {
	QGraphicsSimpleTextItem* item = new QGraphicsSimpleTextItem(text);
	QFont font("Press Start 2P", 9);
	item->setFont(font);
	item->setBrush(color);
	item->setPen(Qt::NoPen);
	item->setPos(x - 30, y);
	item->setZValue(15);
	addItem(item);

	FloatingText ft;
	ft.item = item;
	ft.lifeMs = 600;
	ft.startY = y;
	m_floatingTexts.append(ft);
}

void GameScene::updateFloatingTexts() {
	for (int i = m_floatingTexts.size() - 1; i >= 0; i--) {
		FloatingText& ft = m_floatingTexts[i];
		ft.lifeMs -= TICK_INTERVAL_MS;
		if (ft.lifeMs <= 0) {
			removeItem(ft.item);
			delete ft.item;
			m_floatingTexts.removeAt(i);
			continue;
		}
		// 向上浮动 + 淡出
		double progress = 1.0 - (double)ft.lifeMs / 600.0;
		ft.item->setPos(ft.item->pos().x(), ft.startY - progress * 40.0);
		int alpha = 255 - (int)(progress * 200);
		QColor c = ft.item->brush().color();
		c.setAlpha(std::clamp(alpha, 30, 255));
		ft.item->setBrush(c);
	}
}

/* ============================================================
 * #4 macro_stream 节拍同步特效处理
 * ============================================================ */
void GameScene::processMacroEvents() {
	while (m_macroIndex < m_macroQueue.size()) {
		const MacroEntry& macro = m_macroQueue[m_macroIndex];
		if (macro.timeMs > m_elapsedMs + 200) break;  // 还没到

		if (macro.type == "energy_drop") {
			m_macroEnergyDropMs = MACRO_FLASH_MS;
			// 重拍爆发粒子
			spawnParticleBurst(480, 270, QColor("#FFFFFF"), 12);
			spawnParticleBurst(480, 270, QColor("#FFD700"), 6);
			// 短暂震动
			if (m_shakeMs <= 0) m_shakeMs = 80;
		} else if (macro.type == "energy_buildup") {
			m_macroBuildupMs = MACRO_BUILDUP_MS;
		} else if (macro.type == "silence_gap") {
			m_macroSilenceMs = MACRO_SILENCE_MS;
		}
		m_macroIndex++;
	}
}

/* ============================================================
 * #12 近身闪避粒子
 * ============================================================ */
void GameScene::checkNearMisses() {
	if (!m_player || m_nearMissCooldownMs > 0) return;

	qreal px = m_player->pos().x() + 32;
	qreal py = m_player->pos().y() + 32;

	for (QGraphicsItem* item : items()) {
		if (item->zValue() < 0) continue;
		GameEntity* ge = dynamic_cast<GameEntity*>(item);
		if (!ge || ge->category() != GameEntity::Dodge) continue;
		if (!ge->hasGrown()) continue;

		// 三角尖端位置
		QPolygonF tri = ge->triPolygon();
		if (tri.size() < 3) continue;
		QPointF apex = ge->isPointingUp() ? tri[2] : tri[2];  // 尖端
		// 尖端坐标：尖朝上→顶点在三角上方，尖朝下→顶点在三角下方
		if (ge->isPointingUp()) {
			// 找 Y 最小的点（尖端）
			apex = tri[0];
			for (int j = 1; j < tri.size(); j++)
				if (tri[j].y() < apex.y()) apex = tri[j];
		} else {
			// 找 Y 最大的点（尖端）
			apex = tri[0];
			for (int j = 1; j < tri.size(); j++)
				if (tri[j].y() > apex.y()) apex = tri[j];
		}

		qreal dx = apex.x() - px;
		qreal dy = apex.y() - py;
		qreal dist = std::sqrt(dx * dx + dy * dy);

		if (dist < 55.0 && ge->pos().x() < m_player->pos().x() + 80) {
			// 近身闪避！擦边粒子
			spawnParticleBurst(apex.x(), apex.y(), QColor("#88CCFF"), 5);
			m_nearMissCooldownMs = NEAR_MISS_COOLDOWN_MS;
			break;  // 一帧最多触发一次
		}
	}
}

/* ============================================================
 * #1 粒子对象池
 * ============================================================ */
GameParticle* GameScene::acquireParticle(qreal x, qreal y, qreal vx, qreal vy,
	const QColor& color, int lifeMs, int size)
{
	// 先从池中找已死亡/未在场景中的粒子复用
	for (int i = 0; i < m_particlePool.size(); i++) {
		GameParticle* p = m_particlePool[i];
		if (p->scene() != this || p->isDead()) {
			if (p->scene() == this) removeItem(p);
			p->reset(x, y, vx, vy, color, lifeMs, size);
			// 移到池末尾（LRU 近似）
			m_particlePool.removeAt(i);
			m_particlePool.append(p);
			return p;
		}
	}

	// 池未满：创建新粒子
	if (m_particlePool.size() < MAX_POOL_SIZE) {
		GameParticle* p = new GameParticle(x, y, vx, vy, color, lifeMs, size);
		m_particlePool.append(p);
		return p;
	}

	// 池满了：强制回收最旧的
	GameParticle* oldest = m_particlePool.takeFirst();
	if (oldest->scene() == this) removeItem(oldest);
	oldest->reset(x, y, vx, vy, color, lifeMs, size);
	m_particlePool.append(oldest);
	return oldest;
}

void GameScene::releaseParticle(GameParticle* p) {
	// 粒子保留在池中，等待下次 acquire 时复用
	// 不做额外操作，acquireParticle 会检查 isDead() 或 scene()
	p->hide();  // 隐藏但不从场景移除（下次 acquire 时处理）
}
