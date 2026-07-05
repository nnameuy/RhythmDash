#ifndef PAUSEOVERLAY_H

#define PAUSEOVERLAY_H



#include <QWidget>

#include <QPushButton>
#include <QSlider>
#include <QLabel>



class PauseOverlay : public QWidget {

	Q_OBJECT

public:

	explicit PauseOverlay(QWidget* parent = nullptr);

	void showOverlay();

	void hideOverlay();

	/* #8 音量控制 */
	float volume() const { return m_volume; }
	void setVolume(float vol);

signals:

	void resumeClicked();

	void quitClicked();
	void volumeChanged(float volume);  // #8 音量改变

protected:

	void keyPressEvent(QKeyEvent* event) override;

private:

	QPushButton* m_resumeBtn;

	QPushButton* m_quitBtn;

	/* #8 音量滑块 */
	QSlider* m_volumeSlider = nullptr;
	QLabel* m_volumeLabel = nullptr;
	float m_volume = 0.8f;  // 默认音量 80%

};



#endif

