#include "ResultScreen.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>

ResultScreen::ResultScreen(QWidget* parent)
	: QWidget(parent)
{
	setStyleSheet(
		"background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
		" stop:0 #080820, stop:0.6 #101035, stop:1 #151540);"
	);

	QVBoxLayout* outerLayout = new QVBoxLayout(this);
	outerLayout->setAlignment(Qt::AlignCenter);

	/* 面板卡片 */
	QWidget* panel = new QWidget();
	panel->setFixedSize(480, 420);
	panel->setStyleSheet(
		"background: #1a1a3e;"
		"border: 3px solid #444488;"
	);
	QVBoxLayout* lay = new QVBoxLayout(panel);
	lay->setAlignment(Qt::AlignCenter);
	lay->setSpacing(14);

	/* 标题 */
	m_titleLabel = new QLabel("STAGE CLEAR!");
	m_titleLabel->setAlignment(Qt::AlignCenter);
	m_titleLabel->setStyleSheet(
		"font-size: 24px; font-family: \"Press Start 2P\";"
		" color: #FFD700; border: none;"
	);
	lay->addWidget(m_titleLabel);

	/* 评级大字 */
	m_newBestLabel = new QLabel("");
	m_newBestLabel->setAlignment(Qt::AlignCenter);
	lay->addWidget(m_newBestLabel);

	m_gradeLabel = new QLabel("S");
	m_gradeLabel->setAlignment(Qt::AlignCenter);
	m_gradeLabel->setStyleSheet(
		"font-size: 56px; font-family: \"Press Start 2P\";"
		" font-weight: bold; color: #FFD700; border: none;"
	);
	lay->addWidget(m_gradeLabel);

	/* 歌曲信息 */
	m_songInfoLabel = new QLabel("");
	m_songInfoLabel->setAlignment(Qt::AlignCenter);
	m_songInfoLabel->setStyleSheet(
		"font-size: 10px; font-family: \"Press Start 2P\";"
		" color: #8888AA; border: none;"
	);
	lay->addWidget(m_songInfoLabel);

	lay->addSpacing(8);

	/* 分数 */
	m_scoreLabel = new QLabel("SCORE: 0");
	m_scoreLabel->setAlignment(Qt::AlignCenter);
	m_scoreLabel->setStyleSheet(
		"font-size: 14px; font-family: \"Press Start 2P\";"
		" color: #FFFFFF; border: none;"
	);
	lay->addWidget(m_scoreLabel);

	/* 命中率 */
	m_accLabel = new QLabel("ACCURACY: 0%");
	m_accLabel->setAlignment(Qt::AlignCenter);
	m_accLabel->setStyleSheet(
		"font-size: 11px; font-family: \"Press Start 2P\";"
		" color: #CCCCCC; border: none;"
	);
	lay->addWidget(m_accLabel);

	/* 最大连击 */
	m_comboLabel = new QLabel("MAX COMBO: 0");
	m_comboLabel->setAlignment(Qt::AlignCenter);
	m_comboLabel->setStyleSheet(
		"font-size: 11px; font-family: \"Press Start 2P\";"
		" color: #CCCCCC; border: none;"
	);
	lay->addWidget(m_comboLabel);

	lay->addSpacing(16);

	/* 按钮 */
	QString btnBase =
		"QPushButton {"
		" background: #FF6B35; color: white; font-size: 12px;"
		" font-family: \"Press Start 2P\";"
		" padding: 12px 24px; border: 3px solid #CC5529;"
		" min-width: 180px;"
		"}"
		"QPushButton:hover { background: #FF8C5A; }"
		"QPushButton:pressed {"
		" background: #CC5529; border-color: #994422;"
		" padding-top: 15px; padding-bottom: 9px;"
		"}";

	m_retryBtn = new QPushButton("再来一次");
	m_retryBtn->setStyleSheet(btnBase);
	m_retryBtn->setCursor(Qt::PointingHandCursor);
	connect(m_retryBtn, &QPushButton::clicked, this, &ResultScreen::retryClicked);
	lay->addWidget(m_retryBtn, 0, Qt::AlignCenter);

	m_menuBtn = new QPushButton("返回菜单");
	m_menuBtn->setStyleSheet(btnBase);
	m_menuBtn->setCursor(Qt::PointingHandCursor);
	connect(m_menuBtn, &QPushButton::clicked, this, &ResultScreen::menuClicked);
	lay->addWidget(m_menuBtn, 0, Qt::AlignCenter);

	outerLayout->addWidget(panel);
}

void ResultScreen::showResults(const QString& songTitle, const QString& difficulty,
	int score, double accuracy, int maxCombo,
	int heartsRemaining, bool completed,
	bool isNewBest)
{
	QString grade = calcGrade(accuracy, completed);

	// 标题
	if (completed && heartsRemaining > 0) {
		m_titleLabel->setText("STAGE CLEAR!");
		m_titleLabel->setStyleSheet(
			"font-size: 24px; font-family: \"Press Start 2P\";"
			" color: #FFD700; border: none;"
		);
	} else {
		m_titleLabel->setText("GAME OVER");
		m_titleLabel->setStyleSheet(
			"font-size: 24px; font-family: \"Press Start 2P\";"
			" color: #FF4444; border: none;"
		);
	}

	// 评级
	m_gradeLabel->setText(grade);
	QColor gc = gradeColor(grade);
	m_gradeLabel->setStyleSheet(QString(
		"font-size: 56px; font-family: \"Press Start 2P\";"
		" font-weight: bold; color: %1; border: none;"
	).arg(gc.name()));

	// 歌曲信息
	m_songInfoLabel->setText(QString("%1  [%2]").arg(songTitle, difficulty));

	// 分数 / 命中率 / 连击
	m_scoreLabel->setText(QString("SCORE: %1").arg(score));
	m_accLabel->setText(QString("ACCURACY: %1%").arg(accuracy, 0, 'f', 1));
	m_comboLabel->setText(QString("MAX COMBO: %1").arg(maxCombo));

	// 新纪录标识
	if (isNewBest) {
		m_newBestLabel->setText("NEW BEST!");
		m_newBestLabel->setStyleSheet(
			"font-size: 16px; font-family: \"Press Start 2P\";"
			" color: #FFD700; border: none;"
		);
	} else {
		m_newBestLabel->setText("");
	}

	/* #9 评级弹入动画 */
	m_animPhase = 1;
	m_animFrame = 0;
	m_resultParticles.clear();
	// 初始字体缩小（从 0 弹到正常）
	m_gradeLabel->setFont(QFont("Press Start 2P", 1));
	if (!m_animTimer) {
		m_animTimer = new QTimer(this);
		m_animTimer->setInterval(16);
		connect(m_animTimer, &QTimer::timeout, this, &ResultScreen::animTick);
	}
	m_animTimer->start();

	// S 评级：金色粒子庆祝
	if (grade == "S") {
		spawnResultParticles();
	}
}

QString ResultScreen::calcGrade(double accuracy, bool completed) {
	if (!completed) return "D";
	if (accuracy >= 95.0) return "S";
	if (accuracy >= 85.0) return "A";
	if (accuracy >= 70.0) return "B";
	if (accuracy >= 50.0) return "C";
	return "D";
}

QColor ResultScreen::gradeColor(const QString& grade) {
	if (grade == "S") return QColor("#FFD700");
	if (grade == "A") return QColor("#00B4D8");
	if (grade == "B") return QColor("#44CC44");
	if (grade == "C") return QColor("#CCCC44");
	return QColor("#FF4444"); // D
}

/* ============================================================
 * #9 评级弹入动画 + S 评级庆祝粒子
 * ============================================================ */
void ResultScreen::animTick() {
	m_animFrame++;

	if (m_animPhase == 1) {
		// 弹入动画：从 0% 放大到 120%，再回弹到 100%
		int elapsed = m_animFrame * 16;  // ~60fps
		double t = std::min(1.0, (double)elapsed / 500.0);
		// easeOutBack: 超出后回弹
		double c1 = 1.70158;
		double c3 = c1 + 1.0;
		double scale = 1.0 + c3 * std::pow(t - 1.0, 3) + c1 * std::pow(t - 1.0, 2);
		if (scale < 0.1) scale = 0.1;
		if (scale > 1.5) scale = 1.5;
		if (t >= 0.99) scale = 1.0;

		QFont font("Press Start 2P", (int)(56 * scale));
		m_gradeLabel->setFont(font);

		if (t >= 1.0) {
			m_animPhase = 2;
			m_animTimer->stop();
		}
	}

	// 更新庆祝粒子
	for (int i = m_resultParticles.size() - 1; i >= 0; i--) {
		ResultParticle& rp = m_resultParticles[i];
		rp.x += rp.vx;
		rp.y += rp.vy;
		rp.vy += 0.05f;  // 微重力
		rp.life--;
		if (rp.life <= 0)
			m_resultParticles.removeAt(i);
	}
	if (!m_resultParticles.isEmpty())
		update();
}

void ResultScreen::paintEvent(QPaintEvent* event) {
	QWidget::paintEvent(event);

	if (m_resultParticles.isEmpty()) return;

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, false);
	for (const ResultParticle& rp : m_resultParticles) {
		float ratio = (float)rp.life / 60.0f;
		if (ratio > 1.0f) ratio = 1.0f;
		QColor c = rp.color;
		c.setAlpha((int)(ratio * 220));
		painter.fillRect((int)rp.x, (int)rp.y, rp.size, rp.size, c);
	}
}

void ResultScreen::spawnResultParticles() {
	QRandomGenerator* rng = QRandomGenerator::global();
	// 从面板中心爆发金色/橙色/白色粒子
	int cx = 480, cy = 270;
	for (int i = 0; i < 45; i++) {
		ResultParticle rp;
		rp.x = cx + rng->bounded(200) - 100;
		rp.y = cy + rng->bounded(160) - 80;
		double angle = rng->bounded(360) * 3.14159265 / 180.0;
		double speed = 0.5 + rng->bounded(30) / 10.0;
		rp.vx = std::cos(angle) * speed;
		rp.vy = std::sin(angle) * speed - 1.5f;  // 偏上
		rp.color = (i % 3 == 0) ? QColor("#FFD700") :
	            (i % 3 == 1) ? QColor("#FF8C00") : QColor("#FFFFFF");
		rp.life = 40 + rng->bounded(60);
		rp.size = 2 + rng->bounded(4);
		m_resultParticles.append(rp);
	}
}
