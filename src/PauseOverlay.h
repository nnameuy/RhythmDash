#ifndef PAUSEOVERLAY_H
#define PAUSEOVERLAY_H

#include <QWidget>
#include <QPushButton>

class PauseOverlay : public QWidget {
	Q_OBJECT
public:
	explicit PauseOverlay(QWidget* parent = nullptr);
	void showOverlay();
	void hideOverlay();
signals:
	void resumeClicked();
	void quitClicked();
protected:
	void keyPressEvent(QKeyEvent* event) override;
private:
	QPushButton* m_resumeBtn;
	QPushButton* m_quitBtn;
};

#endif
