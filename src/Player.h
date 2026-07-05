#ifndef PLAYER_H
#define PLAYER_H
#include <QGraphicsPixmapItem>
#include <QVector>
#include <QPixmap>
class Player : public QGraphicsPixmapItem {
public:
	explicit Player(QGraphicsItem* parent = nullptr);
	void goUp();
	void goDown();
	void advance(int phase) override;
	void playHitAnimation();  // K 键击打动画

	/* HP 血条系统 */
	int hp() const { return m_hp; }
	int maxHp() const { return m_maxHp; }
	bool isInvincible() const { return m_invincibleMs > 0; }
	void takeDamage();           // 扣 1 心 + 启动无敌帧
	void resetHP();              // 重置满血
	void recoverHP(int amount = 1);  // #5 回复 HP（最多到 maxHp）
	void applyKnockback(int direction);  // 碰撞弹开：direction = -1(向上弹) 或 +1(向下弹)

	/* 移动状态查询（供 GameScene 生成拖尾粒子） */
	bool isMoving() const { return m_direction != 0; }
	int direction() const { return m_direction; }

private:
	int m_direction = 0; // 0：水平，-1：右上，1：右下
	int m_moveTicks = 0; // 持续移动帧数（用于动画）

	/* 帧动画 */
	QVector<QPixmap> m_frames;      // 预渲染的 4 帧
	int m_frameIndex = 0;           // 当前帧索引
	int m_frameTimerMs = 0;         // 帧累计时间

	/* 击打动画 */
	int m_hitAnimTimerMs = 0;       // 击打动画计时器
	static constexpr int HIT_ANIM_DURATION_MS = 200;

	static constexpr int V_SPEED = 12;
	static constexpr int BOUND_TOP_Y = 0;
	static constexpr int BOUND_BOTTOM_Y = 480;
	static constexpr int PLAYER_X = 270;
	static constexpr int PLAYER_SIZE = 64;
	static constexpr int TICK_MS = 16;
	static constexpr int FRAME_INTERVAL_MS = 150; // 帧切换间隔
	static constexpr int FRAME_COUNT = 4;

	/* HP 系统 */
	int m_hp = 5;
	int m_maxHp = 5;
	int m_invincibleMs = 0;
	static constexpr int INVINCIBLE_DURATION_MS = 1200;

	/* 碰撞弹开 */
	int m_knockbackMs = 0;
	int m_knockbackDir = 0;  // -1=向上弹, 1=向下弹
	static constexpr int KNOCKBACK_DURATION_MS = 250;
	static constexpr int KNOCKBACK_SPEED = 8;
};
#endif
