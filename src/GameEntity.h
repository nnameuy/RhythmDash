#ifndef GAMEENTITY_H
#define GAMEENTITY_H

#include <QGraphicsPixmapItem>

class GameEntity : public QGraphicsPixmapItem {
public:
	GameEntity(const QString& type, const QPixmap& pixmap, qreal y, QGraphicsItem* parent = nullptr);
	void advance(int phase) override;

	QString entityType() { return m_type; }
private:
	QString m_type;
	qreal m_speed;
	double timeMs;

	static constexpr qreal SCREEN_WIDTH = 1920.0;
	static constexpr qreal ADVANCE_SEC = 3.0;
};
#endif