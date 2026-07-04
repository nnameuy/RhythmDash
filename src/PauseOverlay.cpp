#include "PauseOverlay.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QKeyEvent>

PauseOverlay::PauseOverlay(QWidget* parent)
	:QWidget(parent)
{	
	/* 构造暂停界面布局 */
	hide();
	setStyleSheet("background-color: rgba(0, 0, 0, 180);");
	QVBoxLayout* layout = new QVBoxLayout(this);
	layout->setAlignment(Qt::AlignCenter);

	QLabel* title = new QLabel("游戏暂停");
	title->setAlignment(Qt::AlignCenter);
	title->setStyleSheet("font-size: 36px; color: white; font-weight: bold;");
	
	layout->setSpacing(25);
	layout->addWidget(title);

	/* 设计按钮 */
	QString btnStyle = 
		"QPushButton {"
		" background: #FF6B35; color: white; font-size: 20px;"
		" padding: 12px 40px; border: none; border-radius: 8px;"
		" min-width: 200px;"
		"}"
		"QPushButton:hover { background: #FF8C5A; }";

	m_resumeBtn = new QPushButton("继续游戏（ESC）");
	m_resumeBtn->setStyleSheet(btnStyle);
	m_resumeBtn->setCursor(Qt::PointingHandCursor);
	connect(m_resumeBtn, &QPushButton::clicked, this, &PauseOverlay::hideOverlay);
	layout->addWidget(m_resumeBtn, 0, Qt::AlignCenter);
	layout->addSpacing(10);

	m_quitBtn = new QPushButton("返回菜单");
	m_quitBtn->setStyleSheet(btnStyle);
	m_quitBtn->setCursor(Qt::PointingHandCursor);
	connect(m_quitBtn, &QPushButton::clicked, this, &PauseOverlay::quitClicked);
	layout->addWidget(m_quitBtn, 0, Qt::AlignCenter);
	layout->addSpacing(10);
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
	}
	QWidget::keyPressEvent(event);
}