#include "MenuParticles.h"
#include "PixelArt.h"
#include <QPainter>
#include <QRandomGenerator>
#include <QMouseEvent>
#include <QShowEvent>
#include <QHideEvent>
#include <cmath>

MenuParticleOverlay::MenuParticleOverlay(QWidget* parent)
	: QWidget(parent)
{
	/* 透明背景，不阻挡鼠标点击 */
	setAttribute(Qt::WA_TransparentForMouseEvents, true);
	setAttribute(Qt::WA_NoSystemBackground, true);

	/* 通过事件过滤器监听父控件鼠标移动 */
	if (parent) {
		parent->installEventFilter(this);
		parent->setMouseTracking(true);
	}

	/* 构造计时器（约 60fps） */
	m_timer = new QTimer(this);
	m_timer->setInterval(16);
	connect(m_timer, &QTimer::timeout, this, &MenuParticleOverlay::tick);

	hide();  // 默认隐藏
}

void MenuParticleOverlay::start() {
	/* 适应父控件大小 */
	if (parentWidget()) {
		setGeometry(parentWidget()->rect());
		m_width = width();
		m_height = height();
	}
	initStars();
	initMoon();
	initMountains();
	initCityScape();
	show();
	raise();
	m_timer->start();
}

void MenuParticleOverlay::stop() {
	m_timer->stop();
	hide();
	m_particles.clear();
	m_frameCount = 0;
}

void MenuParticleOverlay::showEvent(QShowEvent* event) {
	QWidget::showEvent(event);
	if (parentWidget()) {
		setGeometry(parentWidget()->rect());
		m_width = width();
		m_height = height();
	}
}

void MenuParticleOverlay::hideEvent(QHideEvent* event) {
	QWidget::hideEvent(event);
}

bool MenuParticleOverlay::eventFilter(QObject* obj, QEvent* event) {
	/* 监听父控件鼠标移动，生成拖尾粒子 */
	if (event->type() == QEvent::MouseMove && isVisible()) {
		QMouseEvent* me = static_cast<QMouseEvent*>(event);
		spawnBurst(static_cast<float>(me->pos().x()),
			static_cast<float>(me->pos().y()), 2);
	}
	return false;  // 不消费任何事件
}

void MenuParticleOverlay::spawnBurst(float x, float y, int count) {
	QRandomGenerator* rng = QRandomGenerator::global();

	static const QColor colors[] = {
		QColor("#FF6B35"),  // 橙色
		QColor("#00B4D8"),  // 青色
		QColor("#FFD166"),  // 黄色
		QColor("#FF00FF"),  // 品红
	};
	constexpr int numColors = sizeof(colors) / sizeof(colors[0]);

	for (int i = 0; i < count; i++) {
		Particle p;
		p.x = x + static_cast<float>(rng->bounded(7) - 3);  // -3~+3 偏移
		p.y = y + static_cast<float>(rng->bounded(7) - 3);
		p.vx = static_cast<float>(rng->bounded(30) - 15) / 10.0f;  // -1.5~+1.5
		p.vy = static_cast<float>(rng->bounded(30) - 15) / 10.0f;
		p.color = colors[rng->bounded(numColors)];
		p.maxLife = 60 + rng->bounded(80);   // 60~140 帧 (1~2.3秒)
		p.life = p.maxLife;
		p.pixelSize = 2 + rng->bounded(4);   // 2~5 px
		m_particles.append(p);
	}
}

void MenuParticleOverlay::initStars() {
	QRandomGenerator* rng = QRandomGenerator::global();
	m_stars.clear();
	for (int i = 0; i < 80; i++) {
		StarPixel s;
		s.x = rng->bounded(m_width);
		s.y = rng->bounded(m_height * 3 / 4);  // 星星主要在上半区域
		s.size = 1 + rng->bounded(2);           // 1~2 px
		s.twinklePhase = rng->bounded(180);     // 初相随机
		s.twinklePeriod = 60 + rng->bounded(120); // 1~3 秒周期
		m_stars.append(s);
	}
}

void MenuParticleOverlay::initMoon() {
	m_moonPixmap = makePixelMoon(32, 2);  // 比游戏中稍小
	m_moonX = m_width - 160;
	m_moonY = 25;
}

void MenuParticleOverlay::initMountains() {
	m_mountainScape = QPixmap(m_width, m_height);
	m_mountainScape.fill(Qt::transparent);
	QPainter p(&m_mountainScape);
	p.setPen(Qt::NoPen);

	// 远山（暗色，远处）— 圆润丘陵避免三角与游戏障碍物冲突
	p.setBrush(QColor("#101030"));
	for (int x = -10; x < m_width + 20; ) {
		int hillW = 50 + (x * 7 % 35);
		int hillH = 30 + (x * 13 % 45);
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, m_height), hillW / 2, hillH);
		x += hillW - 10;
	}

	// 近丘陵（稍亮）
	p.setBrush(QColor("#181838"));
	for (int x = -5; x < m_width + 20; ) {
		int hillW = 55 + (x * 11 % 40);
		int hillH = 20 + (x * 9 % 30);
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, m_height), hillW / 2, hillH);
		x += hillW - 14;
	}

	p.end();
}

void MenuParticleOverlay::initCityScape() {
	m_cityScape = QPixmap(m_width, m_height);
	m_cityScape.fill(Qt::transparent);
	QPainter p(&m_cityScape);

	QColor buildingColor("#151528");
	QRandomGenerator rng(42);  // 固定种子保证一致外观

	p.setPen(Qt::NoPen);
	p.setBrush(buildingColor);
	int bh = m_height;
	for (int x = -10; x < m_width + 10; x += 22) {
		int bw = 16 + (rng.bounded(16));
		int bH = 20 + (rng.bounded(50));
		p.fillRect(x, bh - bH, bw, bH, buildingColor);
		for (int wy = bh - bH + 6; wy < bh - 4; wy += 10) {
			for (int wx = x + 3; wx < x + bw - 3; wx += 6) {
				int seed = wx * 1000 + wy;
				if ((seed % 5) == 0)
					p.fillRect(wx, wy, 3, 5, QColor("#2a2a40"));
			}
		}
	}
	p.end();
}

void MenuParticleOverlay::spawnAmbient() {
	QRandomGenerator* rng = QRandomGenerator::global();

	static const QColor colors[] = {
		QColor("#FF6B35"),
		QColor("#00B4D8"),
		QColor("#FFD166"),
		QColor("#FF00FF"),
	};
	constexpr int numColors = sizeof(colors) / sizeof(colors[0]);

	/* 从底部或侧面生成 1 个粒子 */
	Particle p;
	int side = rng->bounded(3);
	if (side == 0) {
		/* 底部 */
		p.x = static_cast<float>(rng->bounded(m_width));
		p.y = static_cast<float>(m_height + 5);
		p.vx = static_cast<float>(rng->bounded(20) - 10) / 10.0f;   // -1.0~+1.0
		p.vy = static_cast<float>(-(rng->bounded(15) + 5)) / 10.0f; // -0.5~-2.0 (向上)
	}
	else if (side == 1) {
		/* 左侧 */
		p.x = -5.0f;
		p.y = static_cast<float>(rng->bounded(m_height));
		p.vx = static_cast<float>(rng->bounded(10) + 5) / 10.0f;    // +0.5~+1.5 (向右)
		p.vy = static_cast<float>(rng->bounded(20) - 10) / 10.0f;
	}
	else {
		/* 右侧 */
		p.x = static_cast<float>(m_width + 5);
		p.y = static_cast<float>(rng->bounded(m_height));
		p.vx = static_cast<float>(-(rng->bounded(10) + 5)) / 10.0f;  // -0.5~-1.5 (向左)
		p.vy = static_cast<float>(rng->bounded(20) - 10) / 10.0f;
	}

	p.color = colors[rng->bounded(numColors)];
	p.maxLife = 100 + rng->bounded(120);  // 100~220 帧 (1.6~3.6秒)
	p.life = p.maxLife;
	p.pixelSize = 2 + rng->bounded(4);    // 2~5 px
	m_particles.append(p);
}

void MenuParticleOverlay::tick() {
	/* 页面不可见时跳过更新 */
	if (!isVisible()) return;
	m_frameCount++;

	/* 控制粒子总数 < 80 */
	while (m_particles.size() > 80) {
		m_particles.removeFirst();
	}

	/* 每 7 帧生成 1 个环境粒子 */
	if (m_frameCount % 7 == 0 && m_particles.size() < 70) {
		spawnAmbient();
	}

	/* #11 星空缓慢漂移 */
	m_starDriftX = (m_starDriftX + 1) % m_width;

	/* #11 流星生成（约每 3~6 秒一个） */
	m_shootingStarTimer++;
	if (m_shootingStarTimer > 180 + rand() % 220 && m_shootingStars.size() < 3) {
		m_shootingStarTimer = 0;
		ShootingStar ss;
		ss.x = rand() % (m_width - 100);
		ss.y = rand() % (m_height / 3);
		ss.vx = 2.5f + (rand() % 20) / 10.0f;   // 2.5~4.5 px/frame 向右下
		ss.vy = 1.5f + (rand() % 15) / 10.0f;    // 1.5~3.0 px/frame
		ss.life = 40 + rand() % 50;               // 40~90 帧
		ss.trailLen = 8 + rand() % 12;
		ss.color = QColor(200 + rand() % 55, 210 + rand() % 45, 255);
		m_shootingStars.append(ss);
	}

	/* #11 更新流星 */
	for (int i = m_shootingStars.size() - 1; i >= 0; i--) {
		ShootingStar& ss = m_shootingStars[i];
		ss.x += ss.vx;
		ss.y += ss.vy;
		ss.life--;
		if (ss.life <= 0 || ss.x > m_width + 50 || ss.y > m_height + 20)
			m_shootingStars.removeAt(i);
	}

	/* 更新所有粒子位置和生命 */
	for (int i = m_particles.size() - 1; i >= 0; i--) {
		Particle& p = m_particles[i];
		p.x += p.vx;
		p.y += p.vy;
		p.life--;

		/* 移除死亡或飞出屏幕的粒子 */
		if (p.life <= 0
			|| p.x < -20 || p.x > m_width + 20
			|| p.y < -20 || p.y > m_height + 20) {
			m_particles.removeAt(i);
		}
	}

	update();  // 触发 paintEvent
}

void MenuParticleOverlay::paintEvent(QPaintEvent*) {
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, false);  // 像素风格，不需要抗锯齿

	/* === 月亮 === */
	painter.drawPixmap(m_moonX, m_moonY, m_moonPixmap);

	/* === 闪烁星空（带漂移） === */
	for (const StarPixel& s : m_stars) {
		// sin 波控制闪烁 alpha
		double phase = (double)((m_frameCount + s.twinklePhase) % s.twinklePeriod) / s.twinklePeriod;
		double alphaFactor = 0.3 + 0.7 * std::abs(std::sin(phase * 3.14159265));
		int alpha = static_cast<int>(60 + 180 * alphaFactor);  // 60~240

		QColor starColor(220, 220, 240, alpha);
		// #11 星空漂移：用 m_starDriftX 偏移，超出屏幕则回绕
		int drawX = (s.x + m_starDriftX / 8) % m_width;
		painter.fillRect(drawX, s.y, s.size, s.size, starColor);
	}

	/* #11 流星绘制 */
	for (const ShootingStar& ss : m_shootingStars) {
		float lifeRatio = (float)ss.life / 80.0f;
		int alpha = (int)(lifeRatio * 200);
		// 尾迹
		for (int t = 0; t < ss.trailLen; t++) {
			int tx = (int)(ss.x - t * ss.vx * 0.7f);
			int ty = (int)(ss.y - t * ss.vy * 0.7f);
			int ta = alpha * (ss.trailLen - t) / ss.trailLen;
			if (ta < 5) continue;
			QColor tc = ss.color;
			tc.setAlpha(ta);
			int sz = (t == 0) ? 3 : ((t < 3) ? 2 : 1);
			painter.fillRect(tx, ty, sz, sz, tc);
		}
	}

	/* === 远山剪影 === */
	painter.drawPixmap(0, 0, m_mountainScape);

	/* === 底部城市剪影 === */
	painter.drawPixmap(0, 0, m_cityScape);

	/* === 浮空粒子 === */
	for (const Particle& p : m_particles) {
		/* 按剩余生命比例计算透明度 */
		float ratio = static_cast<float>(p.life) / static_cast<float>(p.maxLife);
		int alpha = static_cast<int>(ratio * 220);  // 最大 220，不完全不透明
		if (alpha < 10) alpha = 10;                  // 最小可见度

		QColor c = p.color;
		c.setAlpha(alpha);

		/* 生命末期缩小 */
		int size = p.pixelSize;
		if (ratio < 0.3f) {
			size = qMax(1, p.pixelSize - 1);
		}

		painter.fillRect(static_cast<int>(p.x), static_cast<int>(p.y),
			size, size, c);
	}
}
