#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QKeyEvent>
#include <QTimer>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QMap>

/* 最佳成绩记录 */
struct ScoreRecord {
	int bestScore = 0;
	double bestAcc = 0.0;
	int bestCombo = 0;
	QString grade;
	int plays = 0;
};

class QGraphicsScene;
class QGraphicsView;
class GameScene;
class Player;
class PauseOverlay;
class ChartGenerator;
class ResultScreen;

class MainWindow : public QMainWindow {
	Q_OBJECT
private:
	QWidget* createMainMenu();
	QWidget* createSongMenu();
	void switchPage(int targetIdx);
	void setupUI();
	void refreshSongMenu();  // 重建整个歌曲菜单（导入新歌后使用）

	/* 从 assets/data/ 扫描所有可用歌曲 */
	struct SongEntry;
	QVector<SongEntry> scanSongs(const QString& dataDir);

	QStackedWidget* m_stack;
	GameScene* m_scene;
	QGraphicsView* m_view;
	PauseOverlay* m_pauseOverlay;
	ChartGenerator* m_chartGenerator;
	ResultScreen* m_resultsPage;

	/* 歌曲选择状态 */
	QString m_currentJsonPath;
	QString m_currentAudioPath;
	int m_selectedSongIdx = -1;
	int m_selectedDiffIdx = -1;
	QVector<SongEntry> m_cachedSongs;  // 缓存扫描结果
	QVector<QWidget*> m_songCards;     // 左侧歌曲卡片（用于更新高亮）

	/* 右侧详情面板 */
	QWidget* m_detailPanel;
	QLabel* m_detailTitle;
	QLabel* m_detailInfo;
	QLabel* m_detailBest;
	QPushButton* m_startBtn;
	QVector<QPushButton*> m_diffButtons;
	void updateDetailPanel();
	void updateCardHighlights();  // 更新左侧卡片高亮（不重建页面）

	/* 成绩持久化 */
	QMap<QString, ScoreRecord> m_scoreRecords;
	QString m_scoresFilePath;
	void loadScores();
	void saveScores();
	ScoreRecord getBestScore(const QString& songTitle, const QString& difficulty) const;
	bool updateBestRecord(const QString& songTitle, const QString& difficulty,
		int score, double accuracy, int maxCombo, const QString& grade);

private slots:
	/* 导入歌曲按钮点击 */
	void onImportSong();
	void onGameEnded(const QString& songTitle, const QString& difficulty,
		int score, double accuracy, int maxCombo,
		int heartsRemaining, bool completed);

public:
	explicit MainWindow(QWidget* parent = nullptr);
	~MainWindow();
protected:
	void keyPressEvent(QKeyEvent* event) override;
	bool eventFilter(QObject* obj, QEvent* event) override;  // 捕获歌曲卡片点击
};

#endif
