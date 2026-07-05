#ifndef GAMEPARTICLE_H
#define GAMEPARTICLE_H

#include <QGraphicsPixmapItem>
#include <QColor>

/* 单个像素粒子（用于障碍物闪光 + 玩家拖尾）
 * 生命结束后自动标记为 dead，由场景统一清理 */
class GameParticle : public QGraphicsPixmapItem {
public:
	/* x, y: 初始位置
	 * vx, vy: 每帧速度(px/frame)
	 * color: 粒子颜色
	 * lifeMs: 生命时长(ms)
	 * size: 像素方块大小(px) */
	GameParticle(qreal x, qreal y, qreal vx, qreal vy,
		const QColor& color, int lifeMs, int size,
		QGraphicsItem* parent = nullptr);

	void advance(int phase) override;
	bool isDead() const { return m_dead; }

	/* #1 粒子对象池：重置粒子状态以复用 */
	void reset(qreal x, qreal y, qreal vx, qreal vy,
		const QColor& color, int lifeMs, int size);

private:
	qreal m_vx, m_vy;
	int m_lifeMs;
	int m_elapsedMs = 0;
	int m_size;
	QColor m_color;
	bool m_dead = false;

	static constexpr int TICK_MS = 16;
};

#endif
