#include "GameEntity.h"
#include <cmath>
#include <algorithm>

GameEntity::GameEntity(const QString& type, const QPixmap& pixmap,
	qreal targetY, qreal anchorY,
	int growthDurationMs, EntityCategory category,
	QGraphicsItem* parent)
	: QGraphicsPixmapItem(parent), m_type(type)
	, m_targetY(targetY), m_anchorY(anchorY)
	, m_growthDurationMs(growthDurationMs)
	, m_category(category)
{
	m_speed = SCREEN_WIDTH / ADVANCE_SEC;
	setPixmap(pixmap);

	/* 有生长动画：从锚点起始；无生长：直接到位 */
	qreal startY = (growthDurationMs > 0) ? anchorY : targetY;
	setPos(SCREEN_WIDTH, startY);
}

void GameEntity::advance(int phase) {
	if (phase == 0) return;

	/* === 水平移动 === */
	qreal step = m_speed / 60;
	qreal newX = pos().x() - step;
	qreal newY = pos().y();

	/* #2 实体提前剔除：屏幕右侧远处跳过动画计算 */
	if (newX > 960.0 + 300.0) {
		setPos(newX, newY);
		return;
	}

	/* === 生长动画 === */
	if (!m_hasGrown && m_growthDurationMs > 0) {
		m_growthElapsedMs += TICK_MS;
		double t = std::min(1.0, (double)m_growthElapsedMs / m_growthDurationMs);
		double easedT = easeOutBack(t);
		newY = m_anchorY + (m_targetY - m_anchorY) * easedT;
		if (t >= 1.0) {
			m_hasGrown = true;
			newY = m_targetY;
		}
	}

	/* === 击打型脉冲呼吸动画 === */
	if (m_category == Hit) {
		m_pulseTick += TICK_MS;
		m_pulsePhase = (double)(m_pulseTick % PULSE_PERIOD_MS) / PULSE_PERIOD_MS;
		// sin 波映射到 0.85 ~ 1.15
		double pulseScale = 1.0 + 0.15 * std::sin(m_pulsePhase * 2.0 * 3.14159265);
		setTransformOriginPoint(pixmap().width() / 2.0, pixmap().height() / 2.0);
		setScale(pulseScale);
	}

	/* === 科技风拖尾计时 === */
	if (m_sciFi && m_category == Dodge && m_hasGrown) {
		m_trailTimerMs += TICK_MS;
	}

	setPos(newX, newY);
}

void GameEntity::setSciFiTrail(const QColor& trailColor) {
	m_sciFi = true;
	m_trailColor = trailColor;
}

int GameEntity::consumeTrailTimer() {
	if (m_trailTimerMs >= TRAIL_INTERVAL_MS) {
		m_trailTimerMs -= TRAIL_INTERVAL_MS;
		return TRAIL_INTERVAL_MS;
	}
	return 0;
}

double GameEntity::easeOutBack(double t) {
	const double c1 = 1.70158;
	const double c3 = c1 + 1.0;
	return 1.0 + c3 * std::pow(t - 1.0, 3) + c1 * std::pow(t - 1.0, 2);
}

void GameEntity::setTriGeometry(int baseW, int triH, bool pointingUp, int scale) {
	m_triBaseW = baseW;
	m_triHeight = triH;
	m_triPointingUp = pointingUp;
	m_scale = scale;
}

QPolygonF GameEntity::triPolygon() const {
	constexpr int GRID = 48;
	qreal gridCenter = GRID / 2.0;         // 24.0 — 网格中心 X
	qreal halfBase = m_triBaseW / 2.0;     // 底边半宽（网格单位）
	qreal s = static_cast<qreal>(m_scale); // 缩放因子 (默认 6)

	// 将网格坐标 (col, row) 转换为 pixmap 局部像素坐标
	// 网格 (c, r) → 像素 (c*s, r*s) 到 ((c+1)*s, (r+1)*s)
	// 顶点取所在格的中心
	qreal apexX = gridCenter * s;          // 顶点 X（网格中心）
	qreal leftBaseX = (gridCenter - halfBase) * s;
	qreal rightBaseX = (gridCenter + halfBase) * s;

	QPolygonF poly;
	if (m_triPointingUp) {
		// 尖朝上（地面三角）：顶点在上，底边在下
		qreal apexY = (GRID - m_triHeight) * s;   // 顶点 Y（靠上）
		qreal baseY = GRID * s;                    // 底边 Y（pixmap 底部）
		poly << QPointF(leftBaseX, baseY)
		     << QPointF(rightBaseX, baseY)
		     << QPointF(apexX, apexY);
	} else {
		// 尖朝下（天花板三角）：底边在上，顶点在下
		qreal baseY = 0;                           // 底边 Y（pixmap 顶部）
		qreal apexY = m_triHeight * s;             // 顶点 Y（靠下）
		poly << QPointF(leftBaseX, baseY)
		     << QPointF(rightBaseX, baseY)
		     << QPointF(apexX, apexY);
	}

	// 将局部坐标平移到场景坐标
	return poly.translated(pos());
}
