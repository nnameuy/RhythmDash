#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QKeyEvent>
#include <QTimer>
#include <QStackedWidget>

class QGraphicsScene;
class QGraphicsView;
class GameScene;
class Player;
class PauseOverlay;

class MainWindow : public QMainWindow {
	Q_OBJECT
private:
	QWidget* createMainMenu();
	QWidget* createDiffMenu();
	void switchPage(int targetIdx);

	void setupUI();
	QStackedWidget* m_stack;
	GameScene* m_scene;
	QGraphicsView* m_view;
	PauseOverlay* m_pauseOverlay;
public:
	explicit MainWindow(QWidget* parent = nullptr);
	~MainWindow();
protected:
	void keyPressEvent(QKeyEvent* event) override;
};

#endif
