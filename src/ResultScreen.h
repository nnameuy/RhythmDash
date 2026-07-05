#ifndef RESULTSCREEN_H
#define RESULTSCREEN_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVector>

/* #9 结算粒子 */
struct ResultParticle {
	qreal x, y, vx, vy;
	QColor color;
	int life;
	int size;
};

/* 结算界面：通关成功 / 游戏失败 */
class ResultScreen : public QWidget {
	Q_OBJECT
public:
	explicit ResultScreen(QWidget* parent = nullptr);

	/* 填充结算数据 */
	void showResults(const QString& songTitle, const QString& difficulty,
		int score, double accuracy, int maxCombo,
		int heartsRemaining, bool completed,
		bool isNewBest = false);

	/* 根据准确率和是否通关计算评级（MainWindow 也需要调用） */
	static QString calcGrade(double accuracy, bool completed);

signals:
	void retryClicked();
	void menuClicked();

protected:
	void paintEvent(QPaintEvent* event) override;  // #9 粒子绘制

private slots:
	void animTick();  // #9 评级动画帧

private:
	QLabel* m_titleLabel;
	QLabel* m_gradeLabel;
	QLabel* m_scoreLabel;
	QLabel* m_accLabel;
	QLabel* m_comboLabel;
	QLabel* m_songInfoLabel;
	QPushButton* m_retryBtn;
	QPushButton* m_menuBtn;

	QLabel* m_newBestLabel;
	static QColor gradeColor(const QString& grade);

	/* #9 评级弹入动画 */
	QTimer* m_animTimer = nullptr;
	int m_animPhase = 0;          // 0=等待, 1=弹入中, 2=完成
	int m_animFrame = 0;
	QVector<ResultParticle> m_resultParticles;  // S 评级庆祝粒子
	void spawnResultParticles();  // S 评级时生成金色粒子
};

#endif
