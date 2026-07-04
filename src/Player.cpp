#include "Player.h"
#include <QPainter>
#include <algorithm>

Player::Player(QGraphicsItem* parent)
	:QGraphicsPixmapItem(parent)
{
	/* 占位图 */
	QPixmap pixmap(PLAYER_SIZE, PLAYER_SIZE);
	pixmap.fill(Qt::transparent);
	QPainter painter(&pixmap);
	painter.setBrush(QBrush(QColor("#FFFFFF")));
	painter.setPen(Qt::NoPen);
	painter.drawRect(0, 0, PLAYER_SIZE, PLAYER_SIZE);
	painter.end();
	setPixmap(pixmap);

	/* 设置坐标 */
	setPos(PLAYER_X, (BOUND_TOP_Y + BOUND_BOTTOM_Y) / 2);
}


void Player::goDown() {
	m_direction = 1;
}

void Player::goUp() {
	m_direction = -1;
}

void Player::advance(int phase) {
	if (phase == 0) return;

	qreal newY = pos().y() + m_direction * V_SPEED;
	newY = std::clamp(newY, (qreal)BOUND_TOP_Y, (qreal)BOUND_BOTTOM_Y);
	setPos(PLAYER_X, newY);
}