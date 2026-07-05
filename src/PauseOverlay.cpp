#include "PauseOverlay.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QKeyEvent>
PauseOverlay::PauseOverlay(QWidget* parent)
	:QWidget(parent)
{

	/* 构造暂停界面布局 */
	hide();
	setStyleSheet("background-color: rgba(0, 0, 0, 200);");
	QVBoxLayout* layout = new QVBoxLayout(this);
	layout->setAlignment(Qt::AlignCenter);
	QLabel* title = new QLabel("PAUSED");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet("font-size: 24px; font-family: \"Press Start 2P\"; color: white;");
	layout->setSpacing(20);
	layout->addWidget(title);

	/* 设计按钮 */
	QString btnStyle =
		"QPushButton {"
		" background: #FF6B35; color: white; font-size: 14px;"
		" font-family: \"Press Start 2P\";"
		" padding: 12px 30px; border: 3px solid #CC5529; border-radius: 0px;"
		" min-width: 220px;"
		"}"
		"QPushButton:hover { background: #FF8C5A; }"
		"QPushButton:pressed {"
		" background: #CC5529; border-color: #994422;"
		" padding-top: 15px; padding-bottom: 9px;"
		"}";

	m_resumeBtn = new QPushButton("RESUME (ESC)");
	m_resumeBtn->setStyleSheet(btnStyle);
	m_resumeBtn->setCursor(Qt::PointingHandCursor);
	connect(m_resumeBtn, &QPushButton::clicked, this, &PauseOverlay::hideOverlay);
	layout->addWidget(m_resumeBtn, 0, Qt::AlignCenter);
	layout->addSpacing(10);

	m_quitBtn = new QPushButton("MAIN MENU");
	m_quitBtn->setStyleSheet(btnStyle);
	m_quitBtn->setCursor(Qt::PointingHandCursor);
	connect(m_quitBtn, &QPushButton::clicked, this, &PauseOverlay::quitClicked);
	layout->addWidget(m_quitBtn, 0, Qt::AlignCenter);
	layout->addSpacing(16);

	// 音量滑块
	m_volumeLabel = new QLabel(QString("VOL: %1%").arg((int)(m_volume * 100)));
	m_volumeLabel->setAlignment(Qt::AlignCenter);
	m_volumeLabel->setStyleSheet(
		"font-size: 10px; font-family: \"Press Start 2P\"; color: #AAAAAA; background: transparent;");
	layout->addWidget(m_volumeLabel);

	m_volumeSlider = new QSlider(Qt::Horizontal);
	m_volumeSlider->setRange(0, 100);
	m_volumeSlider->setValue((int)(m_volume * 100));
	m_volumeSlider->setFixedWidth(220);
	m_volumeSlider->setCursor(Qt::PointingHandCursor);
	m_volumeSlider->setStyleSheet(
		"QSlider::groove:horizontal { background: #333355; height: 6px; }"
		"QSlider::handle:horizontal { background: #FF6B35; width: 14px; height: 14px; margin: -4px 0; }"
		"QSlider::sub-page:horizontal { background: #FF6B35; }");
	connect(m_volumeSlider, &QSlider::valueChanged, this, [this](int val) {
		m_volume = val / 100.0f;
		m_volumeLabel->setText(QString("VOL: %1%").arg(val));
		emit volumeChanged(m_volume);
	});
	layout->addWidget(m_volumeSlider, 0, Qt::AlignCenter);
	layout->addSpacing(8);
}

void PauseOverlay::setVolume(float vol) {
	m_volume = vol;
	m_volumeSlider->setValue((int)(vol * 100));
	m_volumeLabel->setText(QString("VOL: %1%").arg((int)(vol * 100)));
}

void PauseOverlay::showOverlay() {
	if (parentWidget())
		setGeometry(parentWidget()->rect());
	show();
	raise(); // 把当前Widget提到最高层
	setFocus();
}

void PauseOverlay::hideOverlay() {
	hide();
	emit resumeClicked();
}

void PauseOverlay::keyPressEvent(QKeyEvent* event) {
	if (event->key() == Qt::Key_Escape) {
		hideOverlay();
		event->accept();  // 阻止事件传播到 MainWindow，避免重复暂停
		return;
	}
	QWidget::keyPressEvent(event);
}
