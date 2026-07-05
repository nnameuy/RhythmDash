#ifndef GAMESCENE_H
#define GAMESCENE_H

#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QTimer>
#include <QVector>
#include <QString>
#include <cmath>
#include "PixelArt.h"   // GemShape, getCachedGemPixmap

class Player;
class AudioPlayer;
class ScrollingBackground;
class GameParticle;

// 与 JSON macro_stream 对应的宏观事件
struct MacroEntry {
	qint64 timeMs;
	QString type;
	qint64 durationMs;
	double intensity;
};

/* 宝石链条：连续节拍实体编组，形成可辨识的击打流 */
enum class ChainDirection { Flat, SlopeUp, SlopeDown, SineWave };

struct GemChain {
	int startIndex, endIndex;    // m_spawnQueue 索引范围（含两端）
	qreal baseY;                 // 链基 Y 坐标
	qreal yRange;                // Y 变化幅度（上/下坡 = 40px，正弦 = 20px）
	ChainDirection direction;
	QColor gemColor;
	GemShape gemShape;
};

class GameScene : public QGraphicsScene {
	Q_OBJECT
public:
	explicit GameScene(QObject* parent = nullptr);
	void startGame();
	void pauseGame();
	void resumeGame();
	void endGame();
	void triggerHit();   // K 键击打判定
	void tick();
	Player* get_player();
	void setVolume(float volume);  // 音量控制
	bool loadChart(const QString& jsonPath, const QString& audioPath);

	/* 结算数据 */
	int score() const { return m_score; }
	int maxCombo() const { return m_maxCombo; }
	int totalHits() const { return m_totalHits; }
	int totalMisses() const { return m_totalMisses; }
	QString songTitle() const { return m_songTitle; }
	QString difficultyName() const { return m_difficultyName; }

signals:
	/* 游戏结束信号：通关(completed=true) 或 死亡(completed=false) */
	void gameEnded(const QString& songTitle, const QString& difficulty,
		int score, double accuracy, int maxCombo,
		int heartsRemaining, bool completed);

protected:
	/* 绘制倒计时数字 */
	void drawBackground(QPainter* painter, const QRectF& rect) override;
	/* 绘制 HP 心形 + 连击 HUD */
	void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
	QTimer* m_timer;
	Player* m_player;
	AudioPlayer* m_audio;
	ScrollingBackground* m_background;
	qint64 m_elapsedMs = 0;
	QString m_audioPath;

	struct spawnEntry {
		qint64 timeMs;
		QString type;
		qint64 durationMs;
		double intensity;
	};
	QVector<spawnEntry> m_spawnQueue;
	int m_spawnIndex = 0;
	QVector<MacroEntry> m_macroQueue;

	/* 天地交替计数器 */
	int m_spawnCounter = 0;

	/* 开局倒计时 */
	int m_countdownMs = 0;
	bool m_countdownActive = false;
	static constexpr int COUNTDOWN_TOTAL_MS = 3000;

	/* 像素数字网格 (5×5 字体) */
	static void drawPixelNumber(QPainter* p, int num, int cx, int cy, int size, int alpha);

	/* 辅助：类型+强度→颜色 */
	static QColor colorForType(const QString& type, double intensity = 0.5);
	/* 辅助：类型+强度→三角参数 */
	static void getTriangleParams(const QString& type, double intensity, int& baseW, int& height);
	/* 辅助：决定地面/天花板归属（带交替逻辑） */
	bool isGroundType(const QString& type);
	/* 辅助：在指定位置爆发像素粒子 */
	void spawnParticleBurst(qreal x, qreal y, const QColor& color, int count);
	/* 辅助：是否应生成为击打型宝石 */
	static bool shouldBeHitGem(const QString& type);
	/* 辅助：随机宝石颜色 */
	static QColor randomHitGemColor();
	/* 辅助：连击倍率 */
	static int comboMultiplier(int combo);
	/* 辅助：碰撞检测 */
	void checkCollisions();
	/* 辅助：填补高强度段空白（loadChart 后处理） */
	void fillIntensityGaps();
	/* 辅助：构建节拍链条（loadChart 后处理） */
	void buildGemChains();
	/* 辅助：查询 spawnIndex 是否属于某个链条 */
	bool isInGemChain(int spawnIndex) const;
	/* 辅助：获取 spawnIndex 所属链条 */
	const GemChain* findChainForIndex(int spawnIndex) const;
	/* 辅助：计算链内宝石 Y 坐标 */
	qreal calcChainGemY(const GemChain& chain, int spawnIndex) const;
	/* 辅助：绘制 HP 心形 */
	void drawHP(QPainter* painter);
	/* 辅助：生成像素爱心图标 */
	static QPixmap makeHeartIcon(bool filled, int scale);
	/* 辅助：检测游戏结束条件 */
	void checkGameOver();

	// 计分与统计
	int m_score = 0;
	int m_combo = 0;
	int m_maxCombo = 0;
	int m_totalHits = 0;
	int m_totalMisses = 0;
	int m_gemsMissed = 0;        // 漏掉的宝石计数（飞过屏幕未被击中）
	static constexpr int MISSES_TO_DAMAGE = 3;

	// HP 与胜负
	bool m_gameOver = false;

	// 死亡动画
	int m_deathAnimMs = 0;
	bool m_deathAnimActive = false;
	static constexpr int DEATH_ANIM_DURATION_MS = 1200;

	// 歌曲信息
	QString m_songTitle;
	QString m_difficultyName;
	qint64 m_songDurationMs = 0;

	// 通道宽度控制
	int m_recentOpposingHeight = 0;
	bool m_recentOpposingIsGround = true;
	qint64 m_recentOpposingTimeMs = -9999;
	static constexpr int MIN_CHANNEL_WIDTH = 100;   // 最小安全通道(px)
	static constexpr int MAX_TRI_HEIGHT_PX = 350;   // 单三角最大高度

	// 密度控制
	double m_densityMultiplier = 1.0;
	static constexpr int MIN_SPAWN_INTERVAL_MS = 30;
	qint64 m_lastEntitySpawnMs = -1000;  // 上一次成功 spawn 实体的 timeMs

	// 屏幕震动
	int m_shakeMs = 0;
	static constexpr int SHAKE_DURATION_MS = 200;

	// 击中回弹
	int m_hitBounceMs = 0;
	static constexpr int HIT_BOUNCE_DURATION_MS = 80;
	static constexpr double HIT_BOUNCE_SCALE = 1.03;  // 瞬间放大 3%

	// 空击波纹
	struct AirRipple {
		qreal x, y;
		int elapsedMs;
		static constexpr int DURATION_MS = 300;
	};
	QVector<AirRipple> m_airRipples;

	// 节拍链条
	QVector<GemChain> m_gemChains;
	bool m_chainsBuilt = false;
	static constexpr qint64 CHAIN_MAX_GAP_MS = 400;
	static constexpr int CHAIN_MIN_LENGTH = 2;

	/* 连续 gem 样式共享 */
	QColor m_lastGemColor;
	GemShape m_lastGemShape = GemShape::Diamond;
	qint64 m_lastGemTimeMs = -9999;
	static constexpr qint64 GEM_STYLE_SHARE_MS = 400;

	// 防重叠追踪（替代 static 局部变量）
	qint64 m_lastSpawnMs = -1000;
	bool m_lastWasGround = true;

	static constexpr qint64 SPAWN_LOOKAHEAD_MS = 3000;
	static constexpr int TICK_INTERVAL_MS = 16;

	// 击中飘字反馈
	struct FloatingText {
		QGraphicsSimpleTextItem* item = nullptr;
		int lifeMs = 0;
		qreal startY = 0;
	};
	QVector<FloatingText> m_floatingTexts;
	void spawnFloatingText(qreal x, qreal y, const QString& text, const QColor& color);
	void updateFloatingTexts();

	// macro_stream 节拍同步特效
	int m_macroIndex = 0;
	void processMacroEvents();
	qint64 m_macroEnergyDropMs = 0;     // energy_drop 闪白剩余时间
	qint64 m_macroBuildupMs = 0;         // energy_buildup 蓄力剩余时间
	qint64 m_macroSilenceMs = 0;         // silence_gap 暗化剩余时间
	static constexpr int MACRO_FLASH_MS = 250;
	static constexpr int MACRO_BUILDUP_MS = 1200;
	static constexpr int MACRO_SILENCE_MS = 800;

	// 连击里程碑：屏幕边框光晕 + HP 回复
	int m_comboGlowMs = 0;
	static constexpr int COMBO_GLOW_DURATION_MS = 600;
	int m_lastMilestoneCombo = 0;  // 已达成的最高里程碑（防重复触发）

	// 近身闪避粒子
	int m_nearMissCooldownMs = 0;
	static constexpr int NEAR_MISS_COOLDOWN_MS = 250;
	void checkNearMisses();

	// 粒子对象池（减少运行时 new/delete）
	QVector<GameParticle*> m_particlePool;
	static constexpr int MAX_POOL_SIZE = 350;
	GameParticle* acquireParticle(qreal x, qreal y, qreal vx, qreal vy,
		const QColor& color, int lifeMs, int size);
	void releaseParticle(GameParticle* p);

	// 实体提前剔除：跳过屏幕外实体的 advance
	static constexpr qreal CULL_MARGIN_X = 350.0;
};

#endif
