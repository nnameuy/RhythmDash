#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsPixmapItem>

class Player : public QGraphicsPixmapItem {
public:
	explicit Player(QGraphicsItem* parent = nullptr);
	void goUp();
	void goDown();
	void advance(int phase) override;

private:
	int m_direction = 0; // 0：水平，-1：右上，1：右下
	static constexpr int V_SPEED = 8; // 垂直速度
	static constexpr int BOUND_TOP_Y = 0; // 上边界
	static constexpr int BOUND_BOTTOM_Y = 480; // 下边界
	static constexpr int PLAYER_X = 270; // 玩家固定X
	static constexpr int PLAYER_SIZE = 60; // 玩家大小
};
#endif