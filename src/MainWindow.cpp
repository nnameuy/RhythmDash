#include "MainWindow.h"
#include "Player.h"
#include "GameScene.h"
#include "PauseOverlay.h"

#include <QGraphicsView>
#include <QGraphicsRectItem>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

/* ���� */
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

MainWindow::MainWindow(QWidget* parent)
	:QMainWindow(parent)
{
	setupUI();
}

MainWindow::~MainWindow() {}

QWidget* MainWindow::createMainMenu() {
	QWidget* page = new QWidget();
	page->setStyleSheet("background-color: #1a1a2e;");

	/* ������*/
	QVBoxLayout* layout = new QVBoxLayout(page);
	layout->setContentsMargins(0, 0, 0, 0);

	/* ���� */
	QLabel* title = new QLabel("RhythmDash");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet(
		"font-size: 64px;"
		"font-weight: bold;"
		"color: #FF6B35;"
	);
	layout->addWidget(title);

	/* ��ť���� */
	QVBoxLayout* btnlayout = new QVBoxLayout;
	btnlayout->setAlignment(Qt::AlignCenter);
	btnlayout->setSpacing(20);

	auto makeButton = [](const QString& text, const QString& color) {
		QPushButton* btn = new QPushButton(text);
		btn->setFixedSize(280, 60);
		btn->setCursor(Qt::PointingHandCursor);
		btn->setStyleSheet(QString(
			"QPushButton {"
			"	background-color: %1;"
			"	color: white;"
			"	font-size: 22px;"
			"	font-weight: bold;"
			"	border: none;"
			"	border-radius: 10px;"
			"}"
			"QPushButton:hover {"
			"	background-color: %1;"
			"	opacity: 0.85;"
			"}"
			"QPushButton:pressed {"
			" background-color: %1;"
			" opacity: 0.7;"
			"}"
		).arg(color));
		return btn;
	};
	QPushButton* startBtn = makeButton("��ʼ��Ϸ", "#FF6B35");
	QPushButton* diffBtn = makeButton("�Ѷ�ѡ��", "#00B4D8");
	QPushButton* quitBtn = makeButton("�˳���Ϸ", "#444466");
	btnlayout->addWidget(startBtn, 0, Qt::AlignCenter);
	btnlayout->addWidget(diffBtn, 0, Qt::AlignCenter);
	btnlayout->addWidget(quitBtn, 0, Qt::AlignCenter);

	layout->addLayout(btnlayout);
	layout->addStretch(2);

	/* ���Ӱ�ť��signal��slot�� */
	connect(startBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(1);
	});
	connect(diffBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(1);
	});
	connect(quitBtn, &QPushButton::clicked, m_stack, [this]() {
		QApplication::quit();
	});

	/* version��ǣ���һ��������(? */
	QLabel* version = new QLabel("v0.1.0");
	version->setAlignment(Qt::AlignCenter);
	version->setStyleSheet("color: #555577; font-size: 14px; padding-bottom: 20px;");
	layout->addWidget(version);

	return page;
}

QWidget* MainWindow::createDiffMenu() {
	QWidget* page = new QWidget();
	page->setStyleSheet("background-color: #1f1e33;");

	QVBoxLayout* layout = new QVBoxLayout(page);
	layout->setContentsMargins(40, 20, 40, 20);

	/* ������ */
	QHBoxLayout* topbar = new QHBoxLayout();

	/* ��ת��ť */
	QPushButton* backBtn = new QPushButton("����");
	backBtn->setFixedSize(100, 36);
	backBtn->setCursor(Qt::PointingHandCursor);
	backBtn->setStyleSheet(
		"QPushButton { background: transparent; color: #8888AA;"
		"	font-size: 16px; border: 1px solid #444466; border-radius: 6px; }"
		"	QPushButton:hover { background: #2a2a4e; opacity: 0.85 }"
		"	QPushButton:pressed { background: #2a2a4e; opacity: 0.7 }"
	);
	connect(backBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(0);
	});

	/* ����ѡ����� */
	QLabel* title = new QLabel("ѡ���Ѷ�");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet("font-size: 28px; color: white; font-weight: bold;");

	topbar->addWidget(backBtn);
	topbar->addStretch(1);
	topbar->addWidget(title);
	topbar->addStretch(2);
	layout->addLayout(topbar);

	/* �Ѷ�ѡ�񷽿� */
	struct diffInfo {
		QString name; // �Ѷ�����
		QString desc; // ����
		QString stars; // �Ǳ�
		QString color;
		QString dataFile; // JSON·��
	};

	QVector<diffInfo> difficulties = {
		{"��", "noteϡ�裬������Ϥ����", "����", "#00B4D8", "easy.json"},
		{"��ͨ", "note���У���׼��Ϸ����", "����", "#FFD166", "normal.json"},
		{"����", "note�ܼ�����ս��ļ���", "����", "#FF6B35", "hard.json"},
	};

	QVBoxLayout* cardsLayout = new QVBoxLayout;
	cardsLayout->setSpacing(16);
	for (const auto& diff : difficulties) {
		/* card��ť */
		QPushButton* card = new QPushButton;
		card->setFixedHeight(90);
		card->setCursor(Qt::PointingHandCursor);
		card->setStyleSheet(QString(
			"QPushButton {"
			" background: #222244;"
			" border: 2px solid #333355;"
			" border-radius: 12px;"
			" text-align: left;"
			" padding: 16px 24px;"
			"}"
			"QPushButton:hover {"
			" background: #2a2a55;"
			" border-color: %1;"
			"}"
		).arg(diff.color));
		
		/* card��ť�Ĳ������ */
		QHBoxLayout* cardLayout = new QHBoxLayout(card);
		cardLayout->setContentsMargins(20, 10, 20, 10);
		/* �Ǳ���Ѷ��� */
		QVBoxLayout* leftSide = new QVBoxLayout;
		QLabel* starsLabel = new QLabel(diff.stars);
		starsLabel->setStyleSheet(QString("font-size: 18px; color: %1; ").arg(diff.color));
		QLabel * nameLabel = new QLabel(diff.name);
		nameLabel->setStyleSheet("font-size: 22px; color: white; font-weight: bold;");
		leftSide->addWidget(starsLabel);
		leftSide->addWidget(nameLabel);

		/* description */
		QLabel * descLabel = new QLabel(diff.desc);
		descLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		descLabel->setStyleSheet("font-size: 14px; color: #666699;");
		cardLayout->addLayout(leftSide);
		cardLayout->addStretch(1);
		cardLayout->addWidget(descLabel);
		
		/* card��signal & slot*/
		connect(card, &QPushButton::clicked, [this, diff]() {
			// TODO: �� diff.dataFile ���� GameScene
			// m_scene->loadDifficulty(diff.dataFile);
			switchPage(2); // �е���Ϸҳ��
		});
		cardsLayout->addWidget(card);
	}

	layout->addLayout(cardsLayout);
	layout->addStretch(1);
	return page;
}

void MainWindow::switchPage(int targetIdx) {
	QWidget* currPage = m_stack->currentWidget();
	QWidget* targetPage = m_stack->widget(targetIdx);

	/* ����ǰ����Ϊ�� */
	if (!currPage) {
		m_stack->setCurrentIndex(targetIdx);
		return;
	}

	/* ��ȥ��ǰҳ�� */
	QGraphicsOpacityEffect* fadeOut = new QGraphicsOpacityEffect();
	currPage->setGraphicsEffect(fadeOut);
	QPropertyAnimation* animOut = new QPropertyAnimation(fadeOut, "opacity");

	animOut->setDuration(300);
	animOut->setStartValue(1.0);
	animOut->setEndValue(0.0);

	connect(animOut, &QPropertyAnimation::finished, this, [=]() {
		currPage->setGraphicsEffect(nullptr);
		m_stack->setCurrentIndex(targetIdx);

		/* ��Ƶ��붯�� */
		QGraphicsOpacityEffect* fadeIn = new QGraphicsOpacityEffect();
		targetPage->setGraphicsEffect(fadeIn);
		QPropertyAnimation* animIn = new QPropertyAnimation(fadeIn, "opacity");
		animIn->setDuration(300);
		animIn->setStartValue(0.0);
		animIn->setEndValue(1.0);

		/* �������signal */
		connect(animIn, &QPropertyAnimation::finished, this, [=]() {
			targetPage->setGraphicsEffect(nullptr);
		});

		/* ��ɵ������ */
		animIn->start(QAbstractAnimation::DeleteWhenStopped);

	});
	animOut->start(QAbstractAnimation::DeleteWhenStopped);

}

void MainWindow::setupUI() {
	/* �˵��� */
	m_stack = new QStackedWidget;

	QWidget* page0 = createMainMenu(); // ���˵�
	QWidget* page1 = createDiffMenu(); // �ѶȽ���

	m_stack->addWidget(page0);
	m_stack->addWidget(page1);

	m_stack->setCurrentIndex(0); // �����0ҳ
	setCentralWidget(m_stack);


	/* ��ʼ������ */
	m_scene = new GameScene(this);


	/* ��ʼ����Ұ */
	m_view = new QGraphicsView(m_scene, this);
	m_view->setAlignment(Qt::AlignLeft | Qt::AlignTop);

	m_view->setRenderHint(QPainter::Antialiasing);
	m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_view->setFrameStyle(QFrame::NoFrame);
	m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	QWidget* page2 = m_view; // ��Ϸ����
	m_stack->addWidget(page2);


	setWindowTitle("RhythmDash");
	resize(960, 540);

	/* ��ʼ����ͣ���� */
	m_pauseOverlay = new PauseOverlay(this);
	connect(m_pauseOverlay, &PauseOverlay::resumeClicked, this, [this]() {
		m_scene->startGame();
	});
	connect(m_pauseOverlay, &PauseOverlay::quitClicked, this, [this]() {
		m_scene->endGame();
		switchPage(0);
	});


	/* ������ʱ����������ʱ */
	m_scene->startGame();
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
	if (event->key() == Qt::Key_Escape) {
		if (m_stack->currentIndex() == 2) {
			if (m_pauseOverlay->isVisible()) {
				m_pauseOverlay->hideOverlay();
			}
			else {
				m_pauseOverlay->showOverlay();

			}
		}
		return;
	}
	switch (event->key()) {
	case Qt::Key_Up:
	case Qt::Key_W:
		m_scene->get_player()->goUp();
		break;
	case Qt::Key_Down:
	case Qt::Key_S:
		m_scene->get_player()->goDown();
		break;
	default:
		QMainWindow::keyPressEvent(event);
	}
}
	