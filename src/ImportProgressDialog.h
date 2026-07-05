#ifndef IMPORTPROGRESSDIALOG_H
#define IMPORTPROGRESSDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QTextEdit>
#include <QPushButton>

/* 导入歌曲进度弹窗 */
class ImportProgressDialog : public QDialog {
	Q_OBJECT
public:
	explicit ImportProgressDialog(const QString& songName, QWidget* parent = nullptr);

	/* 追加日志行 */
	void appendLog(const QString& line);

	/* 显示成功信息 */
	void showSuccess(const QString& baseName);

	/* 显示错误信息 */
	void showError(const QString& error);

signals:
	/* 用户点击取消 */
	void cancelled();

private:
	QLabel* m_titleLabel;
	QProgressBar* m_progressBar;
	QTextEdit* m_logArea;
	QPushButton* m_cancelBtn;
};

#endif
