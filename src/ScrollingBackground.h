#ifndef SCROLLINGBACKGROUND_H
#define SCROLLINGBACKGROUND_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>

class ScrollingBackground : public QObject {
	Q_OBJECT
public:
	explicit ScrollingBackground(QGraphicsScene *scene, int sceneWidth, int sceneHeight, QObject *parent = nullptr);
	void advance();
private:
	static constexpr qreal SCREEN_WIDTH = 960.0;
	static constexpr qreal ADVANCE_SEC = 5.0;
	QGraphicsPixmapItem* m_tileA;
	QGraphicsPixmapItem* m_tileB;
	int m_sceneWidth, m_secneHeight;
	qreal m_speed;
};
#endif