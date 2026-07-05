#ifndef GAMEENTITY_H

#define GAMEENTITY_H

#include <QGraphicsPixmapItem>
#include <QPolygonF>

class GameEntity : public QGraphicsPixmapItem {

public:
	/* 实体类别 */
	enum EntityCategory {
		Dodge,  // 避让型：地面/天花板三角障碍物
		Hit     // 击打型：节奏宝石
	};

	/* 构造
	 * type: 音频事件类型 (onset_kick / hold_bass / ...)
	 * pixmap: 像素图
	 * targetY: 生长完成后到达的 Y 坐标
	 * anchorY: 生长起始 Y 坐标（地面=540 或 天花板=0）
	 * growthDurationMs: 生长动画时长(ms)，0 = 无生长直接出现
	 * category: Dodge 或 Hit
	 */
	GameEntity(const QString& type, const QPixmap& pixmap,
		qreal targetY, qreal anchorY,
		int growthDurationMs, EntityCategory category,
		QGraphicsItem* parent = nullptr);

	void advance(int phase) override;

	QString entityType() const { return m_type; }
	EntityCategory category() const { return m_category; }
	bool hasGrown() const { return m_hasGrown; }

	/* 击打型：脉冲呼吸动画进度 (0.0 ~ 1.0) */
	double pulsePhase() const { return m_pulsePhase; }

	/* 科技风拖尾粒子 */
	void setSciFiTrail(const QColor& trailColor);
	bool isSciFi() const { return m_sciFi; }
	const QColor& trailColor() const { return m_trailColor; }
	int consumeTrailTimer();  // 返回 TRAIL_INTERVAL_MS 表示该生成粒子了，否则 0

	/* 三角形几何（用于精确碰撞检测） */
	void setTriGeometry(int baseW, int triH, bool pointingUp, int scale = 6);
	QPolygonF triPolygon() const;  // 返回场景坐标系中的三角形多边形
	bool isPointingUp() const { return m_triPointingUp; }

private:
	QString m_type;
	qreal m_speed;
	qreal m_targetY;
	qreal m_anchorY;
	int m_growthDurationMs;
	int m_growthElapsedMs = 0;
	bool m_hasGrown = false;
	EntityCategory m_category;
	double m_pulsePhase = 0.0;      // 脉冲动画相位
	int m_pulseTick = 0;            // 脉冲计时(ms)

	static constexpr int PULSE_PERIOD_MS = 800;  // 脉冲呼吸周期

	/* 科技风拖尾 */
	bool m_sciFi = false;
	QColor m_trailColor;
	int m_trailTimerMs = 0;
	static constexpr int TRAIL_INTERVAL_MS = 80;

	/* 三角形几何（用于精确碰撞检测） */
	int m_triBaseW = 0;
	int m_triHeight = 0;
	bool m_triPointingUp = false;
	int m_scale = 6;

	static constexpr qreal SCREEN_WIDTH = 1920.0;
	static constexpr qreal ADVANCE_SEC = 3.0;
	static constexpr int TICK_MS = 16;

	/* easeOutBack 缓动：先超出再回弹 */
	static double easeOutBack(double t);
};

#endif
