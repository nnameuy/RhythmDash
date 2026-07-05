#include "ImportProgressDialog.h"
#include <QVBoxLayout>
#include <QFont>

ImportProgressDialog::ImportProgressDialog(const QString& songName, QWidget* parent)
	: QDialog(parent)
{
	setWindowTitle("Import Song");
	setFixedSize(500, 400);
	setModal(true);

	/* 深色背景匹配游戏风格 */
	setStyleSheet(
		"QDialog {"
		" background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
		" stop:0 #080820, stop:0.6 #101035, stop:1 #151540);"
		"}"
		"QLabel { color: white; font-family: \"Press Start 2P\"; }"
		"QProgressBar {"
		"  border: 2px solid #444466; background: #2a2a44;"
		"  text-align: center; color: white; font-size: 10px;"
		"}"
		"QProgressBar::chunk { background: #FF6B35; }"
		"QTextEdit {"
		"  background-color: #0d0d1a; color: #8888AA;"
		"  border: 2px solid #333355; font-family: \"Courier New\";"
		"  font-size: 11px;"
		"}"
	);

	QVBoxLayout* layout = new QVBoxLayout(this);
	layout->setSpacing(12);
	layout->setContentsMargins(20, 20, 20, 20);

	/* 标题 */
	m_titleLabel = new QLabel("Analyzing: " + songName + ".mp3");
	m_titleLabel->setStyleSheet("font-size: 11px; color: #FF6B35;");
	m_titleLabel->setAlignment(Qt::AlignCenter);
	layout->addWidget(m_titleLabel);

	/* 进度条（不确定模式） */
	m_progressBar = new QProgressBar();
	m_progressBar->setRange(0, 0);  // 不确定模式
	m_progressBar->setFixedHeight(20);
	m_progressBar->setTextVisible(false);
	layout->addWidget(m_progressBar);

	/* 日志输出区 */
	m_logArea = new QTextEdit();
	m_logArea->setReadOnly(true);
	m_logArea->setStyleSheet("font-size: 10px;");
	layout->addWidget(m_logArea, 1);  // 占据剩余空间

	/* 取消按钮 */
	m_cancelBtn = new QPushButton("Cancel");
	m_cancelBtn->setFixedSize(120, 36);
	m_cancelBtn->setCursor(Qt::PointingHandCursor);
	m_cancelBtn->setStyleSheet(
		"QPushButton {"
		" background: #444466; color: white; font-size: 12px;"
		" font-family: \"Press Start 2P\";"
		" border: 2px solid #555577; border-radius: 0px;"
		"}"
		"QPushButton:hover { background: #555577; }"
		"QPushButton:pressed { background: #333355; }"
	);
	connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
		m_cancelBtn->setEnabled(false);
		m_cancelBtn->setText("Canceling...");
		emit cancelled();
	});
	layout->addWidget(m_cancelBtn, 0, Qt::AlignCenter);
}

void ImportProgressDialog::appendLog(const QString& line) {
	m_logArea->append(line);
	/* 自动滚动到底部 */
	QTextCursor cursor = m_logArea->textCursor();
	cursor.movePosition(QTextCursor::End);
	m_logArea->setTextCursor(cursor);
}

void ImportProgressDialog::showSuccess(const QString& baseName) {
	m_progressBar->setRange(0, 100);  // 切换为确定模式
	m_progressBar->setValue(100);
	m_titleLabel->setText("Done: " + baseName);
	m_titleLabel->setStyleSheet("font-size: 11px; color: #44CC44;");
	m_cancelBtn->setText("OK");
	m_cancelBtn->setEnabled(true);
	m_cancelBtn->setStyleSheet(
		"QPushButton {"
		" background: #44CC44; color: white; font-size: 12px;"
		" font-family: \"Press Start 2P\";"
		" border: 2px solid #339933; border-radius: 0px;"
		"}"
		"QPushButton:hover { background: #55DD55; }"
	);
	/* 点击确定关闭对话框 */
	m_cancelBtn->disconnect();
	connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void ImportProgressDialog::showError(const QString& error) {
	m_progressBar->setRange(0, 100);
	m_progressBar->setValue(0);
	m_titleLabel->setText("Analysis Failed");
	m_titleLabel->setStyleSheet("font-size: 11px; color: #FF4444;");
	appendLog(error);
	m_cancelBtn->setText("Close");
	m_cancelBtn->setEnabled(true);
	m_cancelBtn->setStyleSheet(
		"QPushButton {"
		" background: #FF4444; color: white; font-size: 12px;"
		" font-family: \"Press Start 2P\";"
		" border: 2px solid #CC3333; border-radius: 0px;"
		"}"
		"QPushButton:hover { background: #FF5555; }"
	);
	m_cancelBtn->disconnect();
	connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}
