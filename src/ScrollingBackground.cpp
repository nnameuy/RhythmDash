#include "ScrollingBackground.h"
#include <QPainter>
#include <QGraphicsScene>
ScrollingBackground::ScrollingBackground(QGraphicsScene* scene, int sceneWidth, int sceneHeight, QObject* parent) 
	: QObject(parent), m_sceneWidth(sceneWidth), m_secneHeight(sceneHeight)
{
	m_speed = SCREEN_WIDTH / ADVANCE_SEC;

	/* 处理两片拼接图片 */
	QPixmap tile(sceneWidth, sceneHeight);
	tile.fill(QColor("#1a1a2e"));
	{
		QPainter p(&tile);
		// 微弱网格线，让滚动可见
		p.setPen(QPen(QColor(0x30, 0x30, 0x50), 1));
		for (int x = 0; x < sceneWidth; x += 80)
			p.drawLine(x, 0, x, sceneHeight);
		for (int y = 0; y <= sceneHeight; y += 90)
			p.drawLine(0, y, sceneWidth, y);
		// 玩家活动区域的上下边界线
		p.setPen(QPen(QColor(0x50, 0x50, 0x70), 2));
		p.drawLine(0, 0, sceneWidth, 0);
		p.drawLine(0, sceneHeight, sceneWidth, sceneHeight);
		p.end();
	}

	m_tileA = new QGraphicsPixmapItem();
	m_tileA->setPixmap(tile);
	m_tileA->setPos(0, 0);
	m_tileA->setZValue(-1);
	scene->addItem(m_tileA);

	m_tileB= new QGraphicsPixmapItem();
	m_tileB->setPixmap(tile);
	m_tileB->setPos(m_sceneWidth, 0);
	m_tileB->setZValue(-1);
	scene->addItem(m_tileB);
}

void ScrollingBackground::advance() {
	qreal step = m_speed / 60.0;

	m_tileA->moveBy(-step, 0);
	m_tileB->moveBy(-step, 0);

	if (m_tileA->x() <= -m_sceneWidth) {
		m_tileA->setPos(m_tileB->x() + m_sceneWidth, 0);
	}
	if (m_tileB->x() <= -m_sceneWidth) {
		m_tileB->setPos(m_tileA->x() + m_sceneWidth, 0);
	}

}