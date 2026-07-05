#ifndef MENUPARTICLES_H
#define MENUPARTICLES_H

#include <QWidget>
#include <QTimer>
#include <QVector>
#include <QColor>
#include <QEvent>

/* 单个粒子 */
struct Particle {
	float x, y;       // 位置
	float vx, vy;     // 速度 (像素/帧)
	QColor color;     // 颜色
	int life;         // 剩余帧数
	int maxLife;      // 初始生命（用于淡出计算）
	int pixelSize;    // 方块大小 (3-6px)
};

/* 背景闪烁星星 */
struct StarPixel {
	int x, y;         // 位置
	int size;         // 大小 (1-3px)
	int twinklePhase; // 闪烁相位 (0~周期)
	int twinklePeriod;// 闪烁周期 (帧)
};

// 流星
struct ShootingStar {
	float x, y;          // 当前位置
	float vx, vy;        // 速度
	int life;            // 剩余帧数
	int trailLen;        // 尾迹长度
	QColor color;
};

/* 主菜单像素粒子特效覆盖层 */
class MenuParticleOverlay : public QWidget {
	Q_OBJECT
public:
	explicit MenuParticleOverlay(QWidget* parent = nullptr);

	void start();  // 开始播放动画
	void stop();   // 停止动画

	/* 在指定位置生成粒子爆发（用于鼠标拖尾） */
	void spawnBurst(float x, float y, int count);

	/* 设置背景图（在 paintEvent 最底层绘制，scaled 到窗口尺寸） */
	void setBackgroundImage(const QString& path);

protected:
	void paintEvent(QPaintEvent* event) override;
	void showEvent(QShowEvent* event) override;
	void hideEvent(QHideEvent* event) override;
	bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
	void tick();  // 每帧更新

private:
	QTimer* m_timer;
	QVector<Particle> m_particles;
	QVector<StarPixel> m_stars;    // 背景星星
	QPixmap m_moonPixmap;          // 预渲染的月亮
	QPixmap m_backgroundRaw;       // 主页背景图（原始尺寸，paintEvent 中动态缩放）
	int m_moonX = 0, m_moonY = 0;  // 月亮位置
	int m_width = 960;
	int m_height = 540;
	int m_frameCount = 0;  // 帧计数，用于控制环境粒子生成频率

	// 流星 + 星空漂移
	QVector<ShootingStar> m_shootingStars;
	int m_starDriftX = 0;        // 星空整体漂移偏移
	int m_shootingStarTimer = 0; // 流星生成计时器

	/* 初始化背景元素 */
	void initStars();
	void initMoon();
	/* 生成一个环境粒子 */
	void spawnAmbient();
};

#endif
