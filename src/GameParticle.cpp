#include "GameParticle.h"
#include <QPainter>
#include <algorithm>

GameParticle::GameParticle(qreal x, qreal y, qreal vx, qreal vy,
	const QColor& color, int lifeMs, int size,
	QGraphicsItem* parent)
	: QGraphicsPixmapItem(parent)
	, m_vx(vx), m_vy(vy)
	, m_lifeMs(lifeMs), m_size(size)
	, m_color(color)
{
	/* 绘制单色像素方块 */
	QPixmap px(size, size);
	px.fill(color);
	setPixmap(px);
	setPos(x, y);
	setZValue(10); // 粒子在实体上层
}

void GameParticle::advance(int phase) {
	if (phase == 0 || m_dead) return;

	m_elapsedMs += TICK_MS;

	/* 生命结束 */
	if (m_elapsedMs >= m_lifeMs) {
		m_dead = true;
		return;
	}

	/* 位置更新 */
	setPos(pos().x() + m_vx, pos().y() + m_vy);

	/* 透明度渐变：生命后半段开始淡出 */
	double lifeRatio = 1.0 - (double)m_elapsedMs / m_lifeMs;
	int alpha = static_cast<int>(std::min(255.0, lifeRatio * 2.0 * 255.0));
	QColor faded = m_color;
	faded.setAlpha(std::clamp(alpha, 0, 255));

	QPixmap px(m_size, m_size);
	px.fill(faded);
	setPixmap(px);

	/* 末期缩小 */
	if (lifeRatio < 0.3) {
		double shrink = lifeRatio / 0.3;
		setScale(std::max(0.2, shrink));
	}
}

/* #1 粒子对象池：重置粒子状态以复用 */
void GameParticle::reset(qreal x, qreal y, qreal vx, qreal vy,
	const QColor& color, int lifeMs, int size)
{
	m_vx = vx;
	m_vy = vy;
	m_lifeMs = lifeMs;
	m_elapsedMs = 0;
	m_size = size;
	m_color = color;
	m_dead = false;
	setPos(x, y);
	setScale(1.0);
	setOpacity(1.0);
	setVisible(true);
	QPixmap px(size, size);
	px.fill(color);
	setPixmap(px);
}
