#ifndef GAMESCENE_H
#define GAMESCENE_H

#include <QGraphicsScene>
#include <QTimer>
#include <QVector>

class Player;
class AudioPlayer;
class ScrollingBackground;

class GameScene : public QGraphicsScene {
	Q_OBJECT
public:
	explicit GameScene(QObject* parent = nullptr);
	void startGame();
	void endGame();
	void tick();

	Player* get_player();
private:
	QTimer* m_timer;
	Player* m_player;
	AudioPlayer* m_audio;
	ScrollingBackground* m_background;
	qint64 m_elapsedMs = 0;

	struct spawnEntry {
		qint64 timeMs;
		QString type;
	};
	QVector<spawnEntry> m_spawnQueue;
	int m_spawnIndex = 0;

};

#endif