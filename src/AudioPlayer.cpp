#include "AudioPlayer.h"

AudioPlayer::AudioPlayer(QObject* parent) 
	:QObject(parent)
{
	m_player = new QMediaPlayer(this);
	m_audioOutput = new QAudioOutput(this);
	m_player->setAudioOutput(m_audioOutput);
	m_audioOutput->setVolume(1.0);

	connect(m_player, &QMediaPlayer::positionChanged, this, &AudioPlayer::positionChanged);
}

void AudioPlayer::load(const QString& filepath) {
	m_player->setSource(QUrl::fromLocalFile(filepath));
}

void AudioPlayer::play() { m_player->play(); }
void AudioPlayer::pause() { m_player->pause(); }
void AudioPlayer::stop() { m_player->stop(); }

qint64 AudioPlayer::positionMs() const{
	return m_player->position();
}

