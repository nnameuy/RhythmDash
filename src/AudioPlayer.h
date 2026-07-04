#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

class AudioPlayer : public QObject {
	Q_OBJECT
public:
	explicit AudioPlayer(QObject* parent = nullptr);
	void load(const QString& filepath);
	void play();
	void pause();
	void stop();
	qint64 positionMs() const;
signals:
	void positionChanged(qint64 ms);
private:
	QMediaPlayer* m_player;
	QAudioOutput* m_audioOutput;

};
#endif