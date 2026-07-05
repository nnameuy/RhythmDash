#include "Player.h"
#include <QPainter>
#include <algorithm>

// 16x16 像素角色网格 (0x00000000 = 透明)
static constexpr QRgb T = 0x00000000;       // 透明
static constexpr QRgb D = 0xFF333333;       // 深色轮廓
static constexpr QRgb S = 0xFFFFCC99;       // 肤色
static constexpr QRgb W = 0xFFFFFFFF;       // 眼白
static constexpr QRgb B = 0xFF222222;       // 瞳孔
static constexpr QRgb H = 0xFF664422;       // 头发

static const QRgb PIXEL_DATA[16][16] = {
	{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
	{T, T, T, T, D, D, H, H, H, H, D, D, T, T, T, T},
	{T, T, T, D, H, H, H, H, H, H, H, H, D, T, T, T},
	{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
	{T, D, H, H, S, S, S, S, S, S, S, S, H, H, D, T},
	{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
	{D, H, H, S, W, B, W, W, W, W, B, W, S, H, H, D},
	{D, H, H, S, W, W, W, B, B, W, W, W, S, H, H, D},
	{D, H, S, S, W, W, W, W, W, W, W, W, S, S, H, D},
	{D, H, S, S, W, B, W, W, W, W, B, W, S, S, H, D},
	{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
	{T, D, H, S, S, S, S, S, S, S, S, S, S, H, D, T},
	{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
	{T, T, T, D, H, H, H, H, H, H, H, H, D, T, T, T},
	{T, T, T, T, D, D, H, H, H, H, D, D, T, T, T, T},
	{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
};
// 跑步帧 1：双腿交错（左腿前右腿后，身体微升）
static const QRgb PIXEL_RUN1[16][16] = {
	{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
	{T, T, T, T, D, D, H, H, H, H, D, D, T, T, T, T},
	{T, T, T, D, H, H, H, H, H, H, H, H, D, T, T, T},
	{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
	{T, D, H, H, S, S, S, S, S, S, S, S, H, H, D, T},
	{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
	{D, H, H, S, W, B, W, W, W, W, B, W, S, H, H, D},
	{D, H, H, S, W, W, W, B, B, W, W, W, S, H, H, D},
	{D, H, S, S, W, W, W, W, W, W, W, W, S, S, H, D},
	{D, H, S, S, W, B, W, W, W, W, B, W, S, S, H, D},
	{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
	{T, D, H, S, S, S, S, S, S, S, S, S, S, H, D, T},
	{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
	{T, T, T, D, D, H, H, H, H, H, H, D, D, T, T, T},
	{T, T, T, T, D, H, H, H, H, H, H, D, T, T, T, T},
	{T, T, T, T, T, D, D, T, T, D, D, T, T, T, T, T},
};

// 跑步帧 2：双腿交错（右腿前左腿后，身体微沉）
static const QRgb PIXEL_RUN2[16][16] = {
	{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
	{T, T, T, T, T, D, D, H, H, H, D, D, T, T, T, T},
	{T, T, T, T, D, H, H, H, H, H, H, H, D, T, T, T},
	{T, T, T, D, H, H, S, S, S, S, S, H, H, D, T, T},
	{T, T, D, H, H, S, S, S, S, S, S, S, H, H, D, T},
	{T, T, D, H, S, S, W, W, W, W, W, S, S, H, D, T},
	{T, D, H, H, S, W, B, W, W, W, B, W, S, H, H, D},
	{T, D, H, H, S, W, W, W, B, B, W, W, S, H, H, D},
	{T, D, H, S, S, W, W, W, W, W, W, W, S, H, H, D},
	{T, D, H, S, S, W, B, W, W, W, B, W, S, H, H, D},
	{T, T, D, H, S, S, W, W, W, W, W, S, S, H, D, T},
	{T, T, D, H, S, S, S, S, S, S, S, S, H, H, D, T},
	{T, T, T, D, H, H, S, S, S, S, H, H, H, D, T, T},
	{T, T, T, T, D, H, H, H, H, H, H, D, D, T, T, T},
	{T, T, T, T, T, D, D, H, H, H, D, T, T, T, T, T},
	{T, T, T, T, T, T, D, D, T, D, D, T, T, T, T, T},
};

// 将 RGB 数组渲染为放大 QPixmap 的辅助函数
static QPixmap renderFrame(const QRgb data[16][16], int scale, int size) {
	QPixmap pixmap(size, size);
	pixmap.fill(Qt::transparent);
	QPainter p(&pixmap);
	for (int r = 0; r < 16; r++) {
		for (int c = 0; c < 16; c++) {
			QRgb color = data[r][c];
			if (qAlpha(color) == 0) continue;
			p.fillRect(c * scale, r * scale, scale, scale, QColor(color));
		}
	}
	p.end();
	return pixmap;
}

Player::Player(QGraphicsItem* parent)
	:QGraphicsPixmapItem(parent)
{
	constexpr int SCALE = 4; // 16x16 * 4 = 64x64

	// 预渲染所有动画帧
	m_frames.resize(FRAME_COUNT);
	m_frames[0] = renderFrame(PIXEL_DATA, SCALE, PLAYER_SIZE);
	m_frames[1] = renderFrame(PIXEL_RUN1, SCALE, PLAYER_SIZE);
	m_frames[2] = renderFrame(PIXEL_DATA, SCALE, PLAYER_SIZE);  // 与 idle 相同（中间帧）
	m_frames[3] = renderFrame(PIXEL_RUN2, SCALE, PLAYER_SIZE);

	setPixmap(m_frames[0]);
	setTransformOriginPoint(PLAYER_SIZE / 2.0, PLAYER_SIZE / 2.0);
	// 设置坐标
	setPos(PLAYER_X, (BOUND_TOP_Y + BOUND_BOTTOM_Y) / 2);
}

void Player::goDown() {
	m_direction = 1;
}

void Player::playHitAnimation() {
	m_hitAnimTimerMs = HIT_ANIM_DURATION_MS;
}

void Player::goUp() {
	m_direction = -1;
}

void Player::takeDamage() {
	if (m_invincibleMs > 0) return;  // 无敌中不受伤害
	m_hp--;
	m_invincibleMs = INVINCIBLE_DURATION_MS;
	if (m_hp < 0) m_hp = 0;
}

void Player::resetHP() {
	m_hp = m_maxHp;
	m_invincibleMs = 0;
}

void Player::recoverHP(int amount) {
	m_hp += amount;
	if (m_hp > m_maxHp) m_hp = m_maxHp;
}

void Player::applyKnockback(int direction) {
	m_knockbackMs = KNOCKBACK_DURATION_MS;
	m_knockbackDir = direction;
}

void Player::advance(int phase) {
	if (phase == 0) return;

	/* === 碰撞弹开（优先级最高，覆盖正常移动） === */
	if (m_knockbackMs > 0) {
		m_knockbackMs -= TICK_MS;
		// 弹开方向：远离碰撞三角
		qreal newY = pos().y() + m_knockbackDir * KNOCKBACK_SPEED;
		newY = std::clamp(newY, (qreal)BOUND_TOP_Y, (qreal)BOUND_BOTTOM_Y);
		setPos(PLAYER_X, newY);
		// 击退期间闪烁红色
		int cycle = (m_knockbackMs / 50) % 2;
		setOpacity(cycle == 0 ? 0.4 : 1.0);
		// 无敌帧递减
		if (m_invincibleMs > 0) {
			m_invincibleMs -= TICK_MS;
			if (m_invincibleMs <= 0) m_invincibleMs = 0;
		}
		if (m_knockbackMs <= 0) {
			m_knockbackMs = 0;
			m_knockbackDir = 0;
			setOpacity(1.0);
		}
		return;
	}

	/* === 垂直移动 === */
	qreal newY = pos().y() + m_direction * V_SPEED;
	newY = std::clamp(newY, (qreal)BOUND_TOP_Y, (qreal)BOUND_BOTTOM_Y);
	setPos(PLAYER_X, newY);

	/* === 击打动画（优先级最高） === */
	if (m_hitAnimTimerMs > 0) {
		m_hitAnimTimerMs -= TICK_MS;
		if (m_hitAnimTimerMs <= 0) {
			m_hitAnimTimerMs = 0;
			m_frameTimerMs = 0;
			setTransform(QTransform());
			setPixmap(m_frames[0]);
		} else {
			float t = (float)m_hitAnimTimerMs / HIT_ANIM_DURATION_MS;
			float scale = 1.0f + 0.2f * t;
			setTransform(QTransform::fromScale(scale, scale));
		}
		// 无敌帧递减（击打动画期间也递减）
		if (m_invincibleMs > 0) {
			m_invincibleMs -= TICK_MS;
			if (m_invincibleMs <= 0) m_invincibleMs = 0;
		}
		return;
	}

	/* === 无敌帧递减 === */
	if (m_invincibleMs > 0) {
		m_invincibleMs -= TICK_MS;
		if (m_invincibleMs <= 0) m_invincibleMs = 0;
	}

	/* === 帧动画 === */
	if (m_direction != 0) {
		// 移动中：每 150ms 切换到下一帧
		m_frameTimerMs += TICK_MS;
		if (m_frameTimerMs >= FRAME_INTERVAL_MS) {
			m_frameTimerMs = 0;
			m_frameIndex = (m_frameIndex + 1) % FRAME_COUNT;
			setPixmap(m_frames[m_frameIndex]);
		}

		// 保留微妙的挤压拉伸效果
		const double s = 0.06;
		double stretchY = 1.0 + s * m_direction;
		double stretchX = 1.0 - s * m_direction;
		setTransform(QTransform::fromScale(stretchX, stretchY));
	} else {
		// 静止：回到第 0 帧 + 正常比例
		m_frameTimerMs = 0;
		if (m_frameIndex != 0) {
			m_frameIndex = 0;
			setPixmap(m_frames[0]);
		}
		setTransform(QTransform());
	}

	/* === 无敌闪烁效果 === */
	if (m_invincibleMs > 0) {
		int cycle = (m_invincibleMs / 80) % 2;
		setOpacity(cycle == 0 ? 0.35 : 1.0);
	} else {
		setOpacity(1.0);
	}
}
