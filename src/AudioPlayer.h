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

	void resume();

	void stop();

	qint64 positionMs() const;

	/* #8 音量控制 */
	void setVolume(float volume);  // 0.0 ~ 1.0
	float volume() const;

signals:

	void positionChanged(qint64 ms);
	void finished();

private:

	QMediaPlayer* m_player;

	QAudioOutput* m_audioOutput;

};

#endif

