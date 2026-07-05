#include "MainWindow.h"
#include "Player.h"
#include "GameScene.h"
#include "PauseOverlay.h"
#include "PixelArt.h"
#include "MenuParticles.h"
#include "ChartGenerator.h"
#include "ImportProgressDialog.h"
#include "ResultScreen.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDateTime>
#include <QCoreApplication>

#include <QGraphicsView>
#include <QGraphicsRectItem>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QScrollArea>
#include <QPainter>
#include <QIcon>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QEvent>
#include <QTimer>
#include <cmath>

/* 页面切换动画 */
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
	page->setStyleSheet("background: #080820;");  // 兜底纯色（背景图由 overlay 绘制）

	// 粒子特效（背景图 + 星空特效，均在 overlay 的 paintEvent 中绘制）
	MenuParticleOverlay* particles = new MenuParticleOverlay(page);
	QString bgPath = QDir::cleanPath(
		QCoreApplication::applicationDirPath() + "/../../../assets/pic/8d67effd-4f74-419e-8510-db79f3dbe7fc.png"
	);
	particles->setBackgroundImage(bgPath);
	particles->start();

	/* 标题区 */
	QVBoxLayout* layout = new QVBoxLayout(page);
	layout->setContentsMargins(0, 0, 0, 0);

	layout->addStretch(1);

	/* 标题 */
	QLabel* title = new QLabel("RhythmDash");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet(
		"font-size: 32px;"
		"font-family: \"Press Start 2P\";"
		"font-weight: bold;"
		"color: #FF6B35;"
		"background: transparent; border: none;"
	);
	layout->addWidget(title);

	// 标题呼吸效果
	QTimer* breathTimer = new QTimer(page);
	int* breathFrame = new int(0);
	QObject::connect(breathTimer, &QTimer::timeout, [title, breathFrame]() {
		(*breathFrame)++;
		float t = (sin(*breathFrame * 0.04f) + 1.0f) * 0.5f;
		int g = 0x6B + (int)(t * 0x21);
		int b = 0x35 + (int)(t * 0x25);
		title->setStyleSheet(QString(
			"font-size: 32px; font-family: \"Press Start 2P\";"
			"background: transparent; border: none;"
			"font-weight: bold; color: #FF%1%2;"
		).arg(g, 2, 16, QChar('0')).arg(b, 2, 16, QChar('0')));
	});
	breathTimer->start(50);

	/* 按钮区域 */
	QVBoxLayout* btnlayout = new QVBoxLayout;
	btnlayout->setAlignment(Qt::AlignCenter);
	btnlayout->setSpacing(20);
	auto makeButton = [](const QString& text, const QString& color) {
		QPushButton* btn = new QPushButton(text);
		btn->setFixedSize(320, 64);
		btn->setCursor(Qt::PointingHandCursor);
		btn->setStyleSheet(QString(
			"QPushButton {"
			"	background-color: %1;"
			"	color: white;"
			"	font-size: 14px;"
			"	font-family: \"Press Start 2P\";"
			"	border: 3px solid %2;"
			"	border-radius: 0px;"
			"	padding: 10px 20px;"
			"}"
			"QPushButton:hover {"
			"	background-color: %2;"
			"}"
			"QPushButton:pressed {"
			"	background-color: %1;"
			"	border-color: white;"
			"	padding-top: 13px;"
			"	padding-bottom: 7px;"
			"}"
		).arg(color, QColor(color).darker(130).name()));
		return btn;
	};
	QPushButton* startBtn = makeButton("START", "#FF6B35");
	QPushButton* diffBtn = makeButton("SONG LIST", "#00B4D8");
	QPushButton* quitBtn = makeButton("QUIT", "#444466");
	btnlayout->addWidget(startBtn, 0, Qt::AlignCenter);
	btnlayout->addWidget(diffBtn, 0, Qt::AlignCenter);
	btnlayout->addWidget(quitBtn, 0, Qt::AlignCenter);
	layout->addLayout(btnlayout);
	layout->addStretch(1);

	/* 添加按钮的 signal 与 slot */
	connect(startBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(1);
	});
	connect(diffBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(1);
	});
	connect(quitBtn, &QPushButton::clicked, m_stack, [this]() {
		QApplication::quit();
	});

	/* 版本号（右下角） */
	QLabel* version = new QLabel("v1.0.0");
	version->setAlignment(Qt::AlignRight | Qt::AlignBottom);
	version->setStyleSheet("color: #444466; font-size: 9px; font-family: \"Press Start 2P\"; background: transparent; padding-right: 16px; padding-bottom: 12px;");
	layout->addWidget(version);

	return page;
}

// 歌曲信息结构
struct SongInfo {
	QString title;
	QString audioFile;
	double durationSec;
	double bpm;
};

// 难度图标配置
struct DiffIcon {
	QString name;
	QString jsonFile;
	QColor color;
	int starCount;
	bool hasSkull;
};

// 歌曲条目（包含所有难度）
struct MainWindow::SongEntry {
	QString baseName;      // "Aorist"
	QString title;
	double durationSec;
	double bpm;
	QString audioFile;     // 音频文件名（如 "Aorist.mp3"）
	QVector<DiffIcon> difficulties;
};

// 从 JSON 文件读取歌曲元数据
static SongInfo loadSongMeta(const QString& jsonPath) {
	SongInfo info;
	QFile file(jsonPath);
	if (file.open(QIODevice::ReadOnly)) {
		QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
		QJsonObject meta = doc.object()["metadata"].toObject();
		info.title = meta["title"].toString();
		info.durationSec = meta["duration_sec"].toDouble();
		QJsonArray bpmMap = meta["bpm_map"].toArray();
		info.bpm = bpmMap.isEmpty() ? 0 : bpmMap[0].toObject()["bpm"].toDouble();
		file.close();
	}
	return info;
}

// 扫描 assets/data/ 下所有可用歌曲
QVector<MainWindow::SongEntry> MainWindow::scanSongs(const QString& dataDir) {
	QVector<SongEntry> results;
	QDir dir(dataDir);
	QStringList files = dir.entryList({"*_BASIC_data.json"}, QDir::Files, QDir::Name);

	for (const QString& basicFile : files) {
		// 从文件名提取基础名: "Aorist_BASIC_data.json" -> "Aorist"
		QString baseName = basicFile;
		baseName.replace("_BASIC_data.json", "");

		SongEntry entry;
		entry.baseName = baseName;

		// 读取元数据
		SongInfo info = loadSongMeta(dataDir + "/" + basicFile);
		if (info.title.isEmpty()) {
			info.title = baseName;  // 没有元数据则使用文件名
		}
		entry.title = info.title;
		entry.durationSec = info.durationSec;
		entry.bpm = info.bpm;

		// 查找音频文件
		QString audioFile = baseName + ".mp3";
		if (QFile::exists(dataDir + "/../audio/" + audioFile)) {
			entry.audioFile = audioFile;
		}

		// 扫描 5 个难度
		static const QStringList diffNames = {"BASIC", "ADVANCED", "EXPERT", "MASTER", "REMASTER"};
		static const QVector<QColor> diffColors = {
			QColor("#00B4D8"), QColor("#FFD166"), QColor("#FF6B35"),
			QColor("#FF4444"), QColor("#FF00FF")
		};
		static const QVector<int> diffStars = {1, 2, 3, 4, 5};
		static const QVector<bool> diffSkull = {false, false, false, true, true};

		for (int i = 0; i < diffNames.size(); i++) {
			QString jsonFile = baseName + "_" + diffNames[i] + "_data.json";
			if (QFile::exists(dataDir + "/" + jsonFile)) {
				DiffIcon d;
				d.name = diffNames[i];
				d.jsonFile = jsonFile;
				d.color = diffColors[i];
				d.starCount = diffStars[i];
				d.hasSkull = diffSkull[i];
				entry.difficulties.append(d);
			}
		}

		results.append(entry);
	}
	return results;
}

QWidget* MainWindow::createSongMenu() {
	QWidget* page = new QWidget();
	page->setStyleSheet(
		"background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
		" stop:0 #0d0d28, stop:0.5 #18183a, stop:1 #1f1e40);"
	);
	QVBoxLayout* layout = new QVBoxLayout(page);
	layout->setContentsMargins(20, 12, 20, 12);

	/* 顶部导航栏 */
	QHBoxLayout* topbar = new QHBoxLayout();
	QPushButton* backBtn = new QPushButton("BACK");
	backBtn->setFixedSize(100, 36);
	backBtn->setCursor(Qt::PointingHandCursor);
	backBtn->setStyleSheet(
		"QPushButton {"
		" background: transparent; color: #8888AA;"
		" font-size: 12px; font-family: \"Press Start 2P\";"
		" border: 2px solid #444466; border-radius: 0px;"
		"}"
		"QPushButton:hover { background: #2a2a4e; }"
		"QPushButton:pressed { padding-top: 2px; padding-bottom: -2px; }"
	);
	connect(backBtn, &QPushButton::clicked, m_stack, [this]() {
		switchPage(0);
	});

	QLabel* title = new QLabel("SELECT SONG");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet("font-size: 20px; font-family: \"Press Start 2P\"; color: white;");
	topbar->addWidget(backBtn);
	topbar->addStretch(1);
	topbar->addWidget(title);
	topbar->addStretch(1);

	/* 导入歌曲按钮 */
	QPushButton* importBtn = new QPushButton("IMPORT");
	importBtn->setFixedSize(120, 36);
	importBtn->setCursor(Qt::PointingHandCursor);
	importBtn->setStyleSheet(
		"QPushButton {"
		" background: transparent; color: #FF6B35;"
		" font-size: 11px; font-family: \"Press Start 2P\";"
		" border: 2px solid #FF6B35; border-radius: 0px;"
		"}"
		"QPushButton:hover { background: #2a2a3e; color: #FF8C5A; }"
		"QPushButton:pressed { padding-top: 2px; }"
	);
	connect(importBtn, &QPushButton::clicked, this, &MainWindow::onImportSong);
	topbar->addWidget(importBtn);
	layout->addLayout(topbar);

	// 左右分栏
	QHBoxLayout* split = new QHBoxLayout();
	split->setSpacing(16);

	/* ---- 左侧：歌曲列表 ---- */
	QWidget* leftPanel = new QWidget();
	leftPanel->setStyleSheet("background: transparent;");
	leftPanel->setFixedWidth(500);
	QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
	leftLayout->setContentsMargins(0, 8, 0, 8);

	QScrollArea* scrollArea = new QScrollArea();
	scrollArea->setWidgetResizable(true);
	scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scrollArea->setStyleSheet(
		"QScrollArea { border: none; background: transparent; }"
		"QScrollBar:vertical { background: #1a1a2e; width: 8px; }"
		"QScrollBar::handle:vertical { background: #444466; border-radius: 0px; }"
			"QScrollBar::handle:vertical:hover { background: #666688; }"
		"QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
	);

	QWidget* scrollContent = new QWidget();
	scrollContent->setStyleSheet("background: transparent;");
	QVBoxLayout* cardsLayout = new QVBoxLayout(scrollContent);
	cardsLayout->setSpacing(8);
	cardsLayout->setContentsMargins(0, 0, 0, 0);

	// 动态扫描歌曲（缓存以供 updateDetailPanel 使用）
	QString exeDir = QCoreApplication::applicationDirPath();
	QString dataDir = QDir::cleanPath(exeDir + "/../../../assets/data");
	QString audioDir = QDir::cleanPath(exeDir + "/../../../assets/audio");
	m_cachedSongs = scanSongs(dataDir);
	const QVector<SongEntry>& songs = m_cachedSongs;

	m_songCards.clear();

	for (int si = 0; si < songs.size(); si++) {
		const SongEntry& song = songs[si];

		/* 歌曲卡片 */
		QWidget* card = new QWidget();
		card->setCursor(Qt::PointingHandCursor);
		card->setProperty("songIdx", si);  // 存储歌曲索引供 eventFilter 使用
		card->installEventFilter(this);     // 捕获鼠标点击
		QString cardBg = (si == m_selectedSongIdx)
			? "background: #3a3a66; border: 3px solid #FF6B35;"
			: "background: #222244; border: 3px solid #333355;";
		card->setStyleSheet(cardBg);
		card->setFixedHeight(80);
		m_songCards.append(card);  // 追踪卡片用于高亮更新
		QHBoxLayout* cardLayout = new QHBoxLayout(card);
		cardLayout->setContentsMargins(14, 8, 14, 8);

		/* 歌曲信息 */
		QVBoxLayout* infoLayout = new QVBoxLayout();
		QLabel* songTitle = new QLabel(song.title);
		songTitle->setStyleSheet(
			"font-size: 14px; font-family: \"Press Start 2P\";"
			" color: #FF6B35; border: none; background: transparent;"
		);
		QString detailText = QString("%1:%2 \267 BPM %3")
			.arg(static_cast<int>(song.durationSec) / 60)
			.arg(static_cast<int>(song.durationSec) % 60, 2, 10, QChar('0'))
			.arg(static_cast<int>(song.bpm));
		QLabel* songDetail = new QLabel(detailText);
		songDetail->setStyleSheet(
			"font-size: 9px; font-family: \"Press Start 2P\";"
			" color: #8888AA; border: none; background: transparent;"
		);
			// 让点击穿透到卡片（用于选中歌曲）
			songTitle->setAttribute(Qt::WA_TransparentForMouseEvents, true);
			songDetail->setAttribute(Qt::WA_TransparentForMouseEvents, true);
		infoLayout->addWidget(songTitle);
		infoLayout->addWidget(songDetail);
		cardLayout->addLayout(infoLayout);
		cardLayout->addStretch(1);

		/* 难度圆点 */
		for (int di = 0; di < song.difficulties.size(); di++) {
			const DiffIcon& d = song.difficulties[di];
			QPushButton* dot = new QPushButton();
			dot->setFixedSize(16, 16);
			dot->setCursor(Qt::PointingHandCursor);
			dot->setStyleSheet(QString(
				"QPushButton {"
				" background: %1; border: 2px solid %2; border-radius: 0px;"
				"}"
				"QPushButton:hover { border-color: white; }"
			).arg(d.color.darker(160).name(), d.color.name()));
			int songIdx = si;
			int diffIdx = di;
			connect(dot, &QPushButton::clicked, this, [this, songIdx, diffIdx]() {
				m_selectedSongIdx = songIdx;
				m_selectedDiffIdx = diffIdx;
				updateDetailPanel();
				updateCardHighlights();  // 只更新高亮，不重建整个页面
			});
			cardLayout->addWidget(dot);
		}

		/* 删除按钮 */
		QPushButton* delBtn = new QPushButton();
		delBtn->setFixedSize(30, 30);
		delBtn->setCursor(Qt::PointingHandCursor);
		delBtn->setToolTip(QString::fromUtf8("Delete Song"));
		delBtn->setIcon(QIcon(makePixelTrash()));
		delBtn->setIconSize(QSize(20, 16));
		delBtn->setStyleSheet(
			"QPushButton { background: transparent; border: 2px solid #FF4444; border-radius: 0px; }"
			"QPushButton:hover { background: #442222; border-color: #FF6666; }"
			"QPushButton:pressed { padding-top: 2px; }"
		);
		QString delBaseName = song.baseName;
		QString delAudioFile = song.audioFile;
		connect(delBtn, &QPushButton::clicked, this, [this, delBaseName, delAudioFile, dataDir, audioDir]() {
			static const QStringList diffs = {"BASIC", "ADVANCED", "EXPERT", "MASTER", "REMASTER"};
			for (const QString& d : diffs)
				QFile::remove(dataDir + "/" + delBaseName + "_" + d + "_data.json");
			QFile::remove(dataDir + "/" + delBaseName + "_data.json");
			QFile::remove(audioDir + "/" + delAudioFile);
			m_selectedSongIdx = -1;
			m_selectedDiffIdx = -1;
			refreshSongMenu();
		});
		cardLayout->addWidget(delBtn);
		cardsLayout->addWidget(card);
	}
	cardsLayout->addStretch(1);
	scrollArea->setWidget(scrollContent);
	leftLayout->addWidget(scrollArea);
	split->addWidget(leftPanel);

	/* ---- 右侧：详情面板 ---- */
	m_detailPanel = new QWidget();
	m_detailPanel->setStyleSheet("background: #1a1a3e; border: 3px solid #444488;");
	QVBoxLayout* detailLayout = new QVBoxLayout(m_detailPanel);
	detailLayout->setContentsMargins(24, 20, 24, 20);
	detailLayout->setSpacing(12);

	QLabel* detailHeader = new QLabel("SONG INFO");
	detailHeader->setAlignment(Qt::AlignCenter);
	detailHeader->setStyleSheet(
		"font-size: 14px; font-family: \"Press Start 2P\";"
		" color: #FF6B35; border: none;"
	);
	detailLayout->addWidget(detailHeader);
	detailLayout->addSpacing(8);

	m_detailTitle = new QLabel("选择一首歌曲");
	m_detailTitle->setAlignment(Qt::AlignCenter);
	m_detailTitle->setWordWrap(true);
	m_detailTitle->setStyleSheet(
		"font-size: 16px; font-family: \"Press Start 2P\";"
		" color: white; border: none;"
	);
	detailLayout->addWidget(m_detailTitle);
	detailLayout->addSpacing(4);

	m_detailInfo = new QLabel("");
	m_detailInfo->setAlignment(Qt::AlignCenter);
	m_detailInfo->setStyleSheet(
		"font-size: 10px; font-family: \"Press Start 2P\";"
		" color: #8888AA; border: none;"
	);
	detailLayout->addWidget(m_detailInfo);
	detailLayout->addSpacing(8);

	QLabel* diffLabel = new QLabel("DIFFICULTY");
	diffLabel->setAlignment(Qt::AlignCenter);
	diffLabel->setStyleSheet(
		"font-size: 10px; font-family: \"Press Start 2P\";"
		" color: #AAAAAA; border: none;"
	);
	detailLayout->addWidget(diffLabel);

	QHBoxLayout* diffRow = new QHBoxLayout();
	diffRow->setAlignment(Qt::AlignCenter);
	diffRow->setSpacing(8);
	m_diffButtons.clear();

	static const QStringList diffNames = {"BASIC", "ADVANCED", "EXPERT", "MASTER", "REMASTER"};
	static const QVector<QColor> diffColors = {
		QColor("#00B4D8"), QColor("#FFD166"), QColor("#FF6B35"),
		QColor("#FF4444"), QColor("#FF00FF")
	};

	for (int i = 0; i < 5; i++) {
		QPushButton* dbtn = new QPushButton(diffNames[i]);
		dbtn->setFixedSize(72, 30);
		dbtn->setCursor(Qt::PointingHandCursor);
		dbtn->setStyleSheet(QString(
			"QPushButton {"
			" background: #2a2a44; color: %1; font-size: 8px;"
			" font-family: \"Press Start 2P\";"
			" border: 2px solid %1; border-radius: 0px;"
			"}"
			"QPushButton:hover { background: #3a3a55; }"
		).arg(diffColors[i].name()));
		int diffIdx = i;
		connect(dbtn, &QPushButton::clicked, this, [this, diffIdx]() {
			m_selectedDiffIdx = diffIdx;
			updateDetailPanel();
		});
		m_diffButtons.append(dbtn);
		diffRow->addWidget(dbtn);
	}
	detailLayout->addLayout(diffRow);
	detailLayout->addSpacing(8);

	m_detailBest = new QLabel("最佳成绩: ---");
	m_detailBest->setAlignment(Qt::AlignCenter);
	m_detailBest->setStyleSheet(
		"font-size: 9px; font-family: \"Press Start 2P\";"
		" color: #666688; border: none;"
	);
	detailLayout->addWidget(m_detailBest);
	detailLayout->addStretch(1);

	m_startBtn = new QPushButton("START");
	m_startBtn->setFixedSize(220, 52);
	m_startBtn->setCursor(Qt::PointingHandCursor);

	// START 按钮脉冲效果
	QTimer* pulseTimer = new QTimer(page);
	int* pulseFrame = new int(0);
	bool* pulseActive = new bool(false);
	QObject::connect(pulseTimer, &QTimer::timeout, [this, pulseFrame, pulseActive]() {
		if (!m_startBtn->isEnabled()) { *pulseActive = false; return; }
		*pulseActive = true;
		(*pulseFrame)++;
		float t = (sin(*pulseFrame * 0.08f) + 1.0f) * 0.5f;
		int r = 0xFF;
		int g = 0x6B + (int)(t * 0x21);
		int b = 0x35 + (int)(t * 0x25);
		m_startBtn->setStyleSheet(QString(
			"QPushButton {"
			" background: #%1%2%3; color: white; font-size: 18px;"
			" font-family: \"Press Start 2P\";"
			" border: 3px solid #CC5529; border-radius: 0px;"
			" padding: 10px 30px;"
			"}"
			"QPushButton:hover { background: #FF8C5A; }"
			"QPushButton:pressed {"
			" background: #CC5529; border-color: #994422;"
			" padding-top: 13px; padding-bottom: 7px;"
			"}"
		).arg(r, 2, 16, QChar('0')).arg(g, 2, 16, QChar('0')).arg(b, 2, 16, QChar('0')));
	});
	// 延迟启动脉冲（等用户选中歌曲后自动生效）
	pulseTimer->start(50);

	m_startBtn->setStyleSheet(
		"QPushButton {"
		" background: #FF6B35; color: white; font-size: 18px;"
		" font-family: \"Press Start 2P\";"
		" border: 3px solid #CC5529; border-radius: 0px;"
		" padding: 10px 30px;"
		"}"
		"QPushButton:hover { background: #FF8C5A; }"
		"QPushButton:pressed {"
		" background: #CC5529; border-color: #994422;"
		" padding-top: 13px; padding-bottom: 7px;"
		"}"
	);
	connect(m_startBtn, &QPushButton::clicked, this, [this, dataDir, audioDir]() {
		const QVector<SongEntry>& songs = m_cachedSongs;
		if (m_selectedSongIdx < 0 || m_selectedDiffIdx < 0) return;
		if (m_selectedSongIdx >= songs.size()) return;
		const SongEntry& song = songs[m_selectedSongIdx];
		if (m_selectedDiffIdx >= song.difficulties.size()) return;
		const DiffIcon& diff = song.difficulties[m_selectedDiffIdx];
		m_currentJsonPath = dataDir + "/" + diff.jsonFile;
		m_currentAudioPath = audioDir + "/" + song.audioFile;
		m_scene->loadChart(m_currentJsonPath, m_currentAudioPath);
		switchPage(2);
		m_scene->startGame();
	});
	detailLayout->addWidget(m_startBtn, 0, Qt::AlignCenter);
	split->addWidget(m_detailPanel, 1);
	layout->addLayout(split, 1);

	// 初始化右侧面板
	if (!songs.isEmpty() && m_selectedSongIdx < 0) {
		m_selectedSongIdx = 0;
		m_selectedDiffIdx = 0;
	}
	updateDetailPanel();

	/* 像素粒子特效覆盖层 */
	MenuParticleOverlay* songParticles = new MenuParticleOverlay(page);
	songParticles->start();

	return page;
}
void MainWindow::switchPage(int targetIdx) {
	QWidget* currPage = m_stack->currentWidget();
	QWidget* targetPage = m_stack->widget(targetIdx);

	/* 如果当前页为空 */
	if (!currPage) {
		m_stack->setCurrentIndex(targetIdx);
		return;
	}

	/* 游戏页（index 2）和结算页（index 3）切换不加动画，避免与场景渲染冲突 */
	int currIdx = m_stack->currentIndex();
	if (currIdx >= 2 || targetIdx >= 2) {
		// 清除当前页可能残留的特效
		currPage->setGraphicsEffect(nullptr);
		m_stack->setCurrentIndex(targetIdx);
		return;
	}

	/* 菜单页之间切换：淡入淡出动画 */
	QGraphicsOpacityEffect* fadeOut = new QGraphicsOpacityEffect();
	currPage->setGraphicsEffect(fadeOut);
	QPropertyAnimation* animOut = new QPropertyAnimation(fadeOut, "opacity");
	animOut->setDuration(300);
	animOut->setStartValue(1.0);
	animOut->setEndValue(0.0);
	connect(animOut, &QPropertyAnimation::finished, this, [=]() {
		currPage->setGraphicsEffect(nullptr);
		m_stack->setCurrentIndex(targetIdx);

		/* 新页面淡入动画 */
		QGraphicsOpacityEffect* fadeIn = new QGraphicsOpacityEffect();
		targetPage->setGraphicsEffect(fadeIn);
		QPropertyAnimation* animIn = new QPropertyAnimation(fadeIn, "opacity");
		animIn->setDuration(300);
		animIn->setStartValue(0.0);
		animIn->setEndValue(1.0);

		/* 完成后清除特效 */
		connect(animIn, &QPropertyAnimation::finished, this, [=]() {
			targetPage->setGraphicsEffect(nullptr);
		});

		/* 开始播放动画 */
		animIn->start(QAbstractAnimation::DeleteWhenStopped);
	});
	animOut->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::setupUI() {
	/* 菜单系统 */
	m_stack = new QStackedWidget;
	QWidget* page0 = createMainMenu();  // 主菜单
	QWidget* page1 = createSongMenu();  // 歌曲选择
	m_stack->addWidget(page0);
	m_stack->addWidget(page1);
	m_stack->setCurrentIndex(0);  // 默认显示第0页
	setCentralWidget(m_stack);
	/* 初始化场景 */
	m_scene = new GameScene(this);
	/* 初始化视野 */
	m_view = new QGraphicsView(m_scene, this);
	m_view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
	// 像素风格不需要抗锯齿
	m_view->setRenderHint(QPainter::Antialiasing, false);
	m_view->setRenderHint(QPainter::SmoothPixmapTransform, false);
	// 视口优化：只重绘变化区域，避免全屏刷新导致掉帧
	m_view->setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
	m_view->setOptimizationFlag(QGraphicsView::DontSavePainterState, true);
	m_view->setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);
	m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_view->setFrameStyle(QFrame::NoFrame);
	m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	QWidget* page2 = m_view;  // 游戏画面
	m_stack->addWidget(page2);
	setWindowTitle("RhythmDash");
	setWindowIcon(QIcon(makePlayerIcon()));
	resize(960, 540);
	/* 初始化暂停菜单 */
	m_pauseOverlay = new PauseOverlay(this);
	connect(m_pauseOverlay, &PauseOverlay::resumeClicked, this, [this]() {
		m_scene->resumeGame();
	});
	// 音量滑块连接
	connect(m_pauseOverlay, &PauseOverlay::volumeChanged, this, [this](float vol) {
		if (m_scene) m_scene->setVolume(vol);
	});
	connect(m_pauseOverlay, &PauseOverlay::quitClicked, this, [this]() {
		m_pauseOverlay->hide();
		m_scene->endGame();
		switchPage(0);
	});
	/* 初始化图表生成器 */
	m_chartGenerator = new ChartGenerator(this);

	/* 初始化结算界面 */
	m_resultsPage = new ResultScreen(this);
	connect(m_resultsPage, &ResultScreen::retryClicked, this, [this]() {
		m_scene->endGame();  // 先清理上一局的实体和状态
		m_scene->loadChart(m_currentJsonPath, m_currentAudioPath);
		switchPage(2);
		m_scene->startGame();
	});
	connect(m_resultsPage, &ResultScreen::menuClicked, this, [this]() {
		switchPage(1);
	});
	m_stack->addWidget(m_resultsPage);  // page 3

	/* 连接游戏结束信号 */
	connect(m_scene, &GameScene::gameEnded, this, &MainWindow::onGameEnded);

	/* 加载历史成绩 */
	loadScores();

	/* 等待用户选择难度后开始游戏 */
}
void MainWindow::keyPressEvent(QKeyEvent* event) {
	if (event->key() == Qt::Key_Escape) {
		if (m_stack->currentIndex() == 2) {
			if (m_pauseOverlay->isVisible()) {
				m_pauseOverlay->hideOverlay();
			}
			else {
				m_scene->pauseGame();
				m_pauseOverlay->showOverlay();
			}
		}
		return;
	}
	/* 游戏按键只在游戏页（index 2）生效 */
	if (m_stack->currentIndex() != 2) {
		QMainWindow::keyPressEvent(event);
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
	case Qt::Key_K:
		if (!m_pauseOverlay->isVisible()) {
			m_scene->triggerHit();
		}
		break;
	default:
		QMainWindow::keyPressEvent(event);
	}
}

void MainWindow::onImportSong() {
	// 选择 MP3 文件
	QString mp3Path = QFileDialog::getOpenFileName(
		this, "Select MP3 Audio File", QString(),
		"MP3 文件 (*.mp3)"
	);
	if (mp3Path.isEmpty()) return;

	// 显示进度弹窗
	QFileInfo fi(mp3Path);
	ImportProgressDialog* dialog = new ImportProgressDialog(fi.completeBaseName(), this);

	// 连接信号
	connect(m_chartGenerator, &ChartGenerator::progressUpdate,
		dialog, &ImportProgressDialog::appendLog);

	connect(m_chartGenerator, &ChartGenerator::generationComplete,
		this, [this, dialog](const QString& baseName) {
			dialog->showSuccess(baseName);
			refreshSongMenu();
		});

	connect(m_chartGenerator, &ChartGenerator::generationFailed,
		this, [dialog](const QString& error) {
			dialog->showError(error);
		});

	connect(dialog, &ImportProgressDialog::cancelled,
		m_chartGenerator, &ChartGenerator::cancel);

	dialog->show();

	// 复制 MP3 到 assets/audio/ 并开始分析
	QString exeDir = QCoreApplication::applicationDirPath();
	QString audioDir = QDir::cleanPath(exeDir + "/../../../assets/audio");
	QString destPath = audioDir + "/" + fi.fileName();

	// 如果同名文件已存在，自动追加编号
	if (QFile::exists(destPath)) {
		int n = 2;
		QString base = fi.completeBaseName();
		while (QFile::exists(destPath)) {
			destPath = audioDir + "/" + base + "_" + QString::number(n) + ".mp3";
			n++;
		}
	}

	if (!QFile::copy(mp3Path, destPath)) {
		dialog->showError("Cannot copy file. Check disk space.");
		return;
	}

	dialog->appendLog("Copied: " + destPath);
	m_chartGenerator->generate(destPath);
}

void MainWindow::updateDetailPanel() {
	if (!m_detailPanel) return;

	// 使用缓存的歌曲列表
	const QVector<SongEntry>& songs = m_cachedSongs;

	bool valid = (m_selectedSongIdx >= 0 && m_selectedSongIdx < songs.size());

	if (!valid) {
		m_detailTitle->setText("Select a Song");
		m_detailInfo->setText("");
		m_detailBest->setText("BEST: ---");
		m_startBtn->setEnabled(false);
		return;
	}

	const SongEntry& song = songs[m_selectedSongIdx];

	m_detailTitle->setText(song.title);

	QString infoText;
	if (m_selectedDiffIdx >= 0 && m_selectedDiffIdx < song.difficulties.size()) {
		const DiffIcon& diff = song.difficulties[m_selectedDiffIdx];
		infoText = QString("BPM: %1 | %2:%3 | %4")
			.arg(static_cast<int>(song.bpm))
			.arg(static_cast<int>(song.durationSec) / 60)
			.arg(static_cast<int>(song.durationSec) % 60, 2, 10, QChar('0'))
			.arg(diff.name);
	} else {
		infoText = QString("BPM: %1 | %2:%3")
			.arg(static_cast<int>(song.bpm))
			.arg(static_cast<int>(song.durationSec) / 60)
			.arg(static_cast<int>(song.durationSec) % 60, 2, 10, QChar('0'));
	}
	m_detailInfo->setText(infoText);

	// 显示历史最佳成绩
	if (m_selectedDiffIdx >= 0 && m_selectedDiffIdx < song.difficulties.size()) {
		const DiffIcon& diff = song.difficulties[m_selectedDiffIdx];
		ScoreRecord rec = getBestScore(song.title, diff.name);
		if (rec.plays > 0) {
			m_detailBest->setText(QString("BEST: %1 (%2%)  %3")
				.arg(rec.bestScore).arg(rec.bestAcc, 0, 'f', 1).arg(rec.grade));
			// 根据评级变色
			static const QMap<QString, QColor> gradeColors = {
				{"S", QColor("#FFD700")}, {"A", QColor("#00B4D8")},
				{"B", QColor("#44CC44")}, {"C", QColor("#CCCC44")}, {"D", QColor("#FF4444")}
			};
			QColor gc = gradeColors.value(rec.grade, QColor("#666688"));
			m_detailBest->setStyleSheet(QString(
				"font-size: 9px; font-family: \"Press Start 2P\";"
				" color: %1; border: none;"
			).arg(gc.name()));
		} else {
			m_detailBest->setText("BEST: ---");
			m_detailBest->setStyleSheet(
				"font-size: 9px; font-family: \"Press Start 2P\";"
				" color: #666688; border: none;"
			);
		}
	} else {
		m_detailBest->setText("BEST: ---");
	}

	// 高亮选中的难度按钮
	static const QVector<QColor> diffColors = {
		QColor("#00B4D8"), QColor("#FFD166"), QColor("#FF6B35"),
		QColor("#FF4444"), QColor("#FF00FF")
	};
	for (int i = 0; i < m_diffButtons.size(); i++) {
		bool sel = (i == m_selectedDiffIdx);
		m_diffButtons[i]->setStyleSheet(QString(
			"QPushButton {"
			" background: %1; color: %2; font-size: 8px;"
			" font-family: \"Press Start 2P\";"
			" border: 2px solid %3; border-radius: 0px;"
			"}"
			"QPushButton:hover { background: %4; }"
		).arg(sel ? diffColors[i].name() : "#2a2a44",
		      sel ? "#FFFFFF" : diffColors[i].name(),
		      sel ? "#FFFFFF" : diffColors[i].name(),
		      sel ? diffColors[i].lighter(120).name() : "#3a3a55"));
	}

	m_startBtn->setEnabled(true);
}

// 成绩持久化
void MainWindow::loadScores() {
	m_scoresFilePath = QCoreApplication::applicationDirPath() + "/scores.json";
	QFile file(m_scoresFilePath);
	if (!file.open(QIODevice::ReadOnly)) return;

	QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
	file.close();
	if (!doc.isObject()) return;

	QJsonObject root = doc.object();
	for (auto it = root.begin(); it != root.end(); ++it) {
		QJsonObject obj = it.value().toObject();
		ScoreRecord rec;
		rec.bestScore = obj["bestScore"].toInt();
		rec.bestAcc = obj["bestAccuracy"].toDouble();
		rec.bestCombo = obj["bestCombo"].toInt();
		rec.grade = obj["grade"].toString();
		rec.plays = obj["plays"].toInt();
		m_scoreRecords[it.key()] = rec;
	}
}

void MainWindow::saveScores() {
	QJsonObject root;
	for (auto it = m_scoreRecords.constBegin(); it != m_scoreRecords.constEnd(); ++it) {
		QJsonObject obj;
		obj["bestScore"] = it->bestScore;
		obj["bestAccuracy"] = it->bestAcc;
		obj["bestCombo"] = it->bestCombo;
		obj["grade"] = it->grade;
		obj["plays"] = it->plays;
		root[it.key()] = obj;
	}
	QJsonDocument doc(root);
	QFile file(m_scoresFilePath);
	if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		file.write(doc.toJson(QJsonDocument::Indented));
		file.close();
	}
}

ScoreRecord MainWindow::getBestScore(const QString& songTitle, const QString& difficulty) const {
	QString key = songTitle + "::" + difficulty;
	return m_scoreRecords.value(key);
}

bool MainWindow::updateBestRecord(const QString& songTitle, const QString& difficulty,
	int score, double accuracy, int maxCombo, const QString& grade)
{
	QString key = songTitle + "::" + difficulty;
	bool isNewBest = false;

	if (!m_scoreRecords.contains(key)) {
		ScoreRecord rec;
		rec.bestScore = score;
		rec.bestAcc = accuracy;
		rec.bestCombo = maxCombo;
		rec.grade = grade;
		rec.plays = 1;
		m_scoreRecords[key] = rec;
		isNewBest = true;
	} else {
		ScoreRecord& rec = m_scoreRecords[key];
		rec.plays++;
		if (score > rec.bestScore) {
			rec.bestScore = score;
			isNewBest = true;
		}
		if (accuracy > rec.bestAcc) rec.bestAcc = accuracy;
		if (maxCombo > rec.bestCombo) rec.bestCombo = maxCombo;
		static const QStringList gradeOrder = {"D", "C", "B", "A", "S"};
		int oldIdx = gradeOrder.indexOf(rec.grade);
		int newIdx = gradeOrder.indexOf(grade);
		if (newIdx > oldIdx) rec.grade = grade;
	}

	saveScores();
	return isNewBest;
}

void MainWindow::onGameEnded(const QString& songTitle, const QString& difficulty,
	int score, double accuracy, int maxCombo,
	int heartsRemaining, bool completed)
{
	// 计算评级并保存成绩
	QString grade = ResultScreen::calcGrade(accuracy, completed);
	bool isNewBest = updateBestRecord(songTitle, difficulty, score, accuracy, maxCombo, grade);

	m_resultsPage->showResults(songTitle, difficulty, score, accuracy,
		maxCombo, heartsRemaining, completed, isNewBest);
	switchPage(3);
}

void MainWindow::updateCardHighlights() {
	for (int i = 0; i < m_songCards.size(); i++) {
		QWidget* card = m_songCards[i];
		bool sel = (i == m_selectedSongIdx);
		card->setStyleSheet(sel
			? "background: #3a3a66; border: 3px solid #FF6B35;"
			: "background: #222244; border: 3px solid #333355;");
	}
}

void MainWindow::refreshSongMenu() {
	QWidget* oldPage = m_stack->widget(1);
	QWidget* newPage = createSongMenu();
	m_stack->removeWidget(oldPage);
	oldPage->deleteLater();
	m_stack->insertWidget(1, newPage);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
	// 卡片 hover 左边框高亮
	if (event->type() == QEvent::Enter) {
		QWidget* card = qobject_cast<QWidget*>(obj);
		if (card && card->property("songIdx").isValid()) {
			int songIdx = card->property("songIdx").toInt();
			if (songIdx != m_selectedSongIdx) {
				card->setStyleSheet("background: #2a2a55; border: 3px solid #555577;"
					" border-left: 3px solid #FF6B35;");
			}
		}
	}
	if (event->type() == QEvent::Leave) {
		QWidget* card = qobject_cast<QWidget*>(obj);
		if (card && card->property("songIdx").isValid()) {
			int songIdx = card->property("songIdx").toInt();
			if (songIdx != m_selectedSongIdx) {
				card->setStyleSheet("background: #222244; border: 3px solid #333355;");
			}
		}
	}
	if (event->type() == QEvent::MouseButtonPress) {
		QWidget* card = qobject_cast<QWidget*>(obj);
		if (card && card->property("songIdx").isValid()) {
			int songIdx = card->property("songIdx").toInt();
			if (songIdx >= 0 && songIdx < m_cachedSongs.size()) {
				m_selectedSongIdx = songIdx;
				// 默认选中第一个可用难度
				const SongEntry& song = m_cachedSongs[songIdx];
				if (!song.difficulties.isEmpty() && m_selectedDiffIdx < 0) {
					m_selectedDiffIdx = 0;
				}
				updateDetailPanel();
				updateCardHighlights();
			}
		}
	}
	return QMainWindow::eventFilter(obj, event);
}
