#include "GameScene.h"
#include "GameEntity.h"
#include "ScrollingBackground.h"
#include "Player.h"
#include "AudioPlayer.h"

#include <QTimer>
#include <QPainter>
#include <QDir>
#include <QCoreApplication>

GameScene::GameScene(QObject* parent)
	:QGraphicsScene(parent)
{
	setSceneRect(0, 0, 960, 540);
	setBackgroundBrush(QBrush(QColor("#1f1e33")));
	m_background = new ScrollingBackground(this, 960, 540, this);

	/* 添加玩家item */
	m_player = new Player();
	addItem(m_player);

	/* 构造计时器 */
	m_timer = new QTimer(this);
	connect(m_timer, &QTimer::timeout, this, &GameScene::tick);

	/* 构造音频播放器 */
	m_audio = new AudioPlayer(this);
	connect(m_audio, &AudioPlayer::positionChanged, this, [this](qint64 ms) {
		m_elapsedMs = ms;
	});
}

void GameScene::startGame() {
	m_elapsedMs = 0;
	m_spawnIndex = 0;
	m_timer->start(16);
	QString exeDir = QCoreApplication::applicationDirPath();
	QString assetPath = QDir::cleanPath(exeDir + "/../../../assets/audio/Aorist.mp3");
	m_audio->load(assetPath);
	m_audio->play();
}

void GameScene::endGame() {
	m_timer->stop();
	m_audio->stop();
}

/* 每一帧后执行的游戏内容 */
void GameScene::tick() {
	/* 计时器变动 */
	m_elapsedMs += 16;
	/* 背景移动*/
	m_background->advance();
	/* 生成对应时间的实体 */
	while (m_spawnIndex <= m_spawnQueue.size() - 1) {
		const spawnEntry& entry = m_spawnQueue[m_spawnIndex];
		/* 判定是否轮到当前实体生成。*/
		if (entry.timeMs - m_elapsedMs > 2000) break;
		/* 构造对应的GameEntity */
		QPixmap pixmap(60, 60);
		pixmap.fill(Qt::transparent);
		//依旧占位，等有美术素材了再说ww
		QPainter p(&pixmap);
		p.setBrush(QBrush(QColor("#888888")));
		p.setPen(Qt::NoPen);
		p.drawRect(0, 0, 60, 60);
		p.end();
		qreal curr_y = 400;
		if (entry.type == "onset_kick" || entry.type == "hold_bass") curr_y = 600;
		if (entry.type == "onset_snare" || entry.type == "hold_melody") curr_y = 200;
		GameEntity *entity = new GameEntity(entry.type, pixmap, curr_y);
		addItem(entity);
		if (m_spawnIndex != m_spawnQueue.size() - 1)
			m_spawnIndex++;
	}
	/* 推进已生成的所有实体 */
	advance();
	/* 清理飞出屏幕范围内的实体 */
	QList<QGraphicsItem*> trash;
	for (QGraphicsItem* item : items()) {
		if (item->pos().x() < -100 && item->zValue() >= 0)
			trash.append(item);
	}
	for (QGraphicsItem* item : trash) {
		removeItem(item);
		delete item;
	}
}
Player* GameScene::get_player() {
	return m_player;
}
