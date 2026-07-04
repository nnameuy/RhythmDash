#include "GameEntity.h"

GameEntity::GameEntity(const QString& type, const QPixmap& pixmap, qreal y, QGraphicsItem* parent) 
	:m_type(type), QGraphicsPixmapItem(parent)
{
	m_speed = SCREEN_WIDTH / ADVANCE_SEC;
	setPixmap(pixmap);
	setPos(SCREEN_WIDTH, y);
}

void GameEntity::advance(int phase) {
	if (phase == 0) return;
	qreal step = m_speed / 60;
	setPos(pos().x() - step, pos().y());
}
