#ifndef CHARTGENERATOR_H
#define CHARTGENERATOR_H

#include <QObject>
#include <QProcess>
#include <QString>

/* 封装 Python analyzer.py 的 QProcess 调用 */
class ChartGenerator : public QObject {
	Q_OBJECT
public:
	explicit ChartGenerator(QObject* parent = nullptr);
	~ChartGenerator();

	/* 开始生成：传入 MP3 绝对路径 */
	void generate(const QString& mp3Path);

	/* 取消当前生成 */
	void cancel();

	bool isRunning() const;

signals:
	/* 实时输出（stdout/stderr 每一行） */
	void progressUpdate(const QString& line);

	/* 生成成功：返回歌曲基础名（如 "Aorist"） */
	void generationComplete(const QString& baseName);

	/* 生成失败：返回错误信息 */
	void generationFailed(const QString& error);

private slots:
	void onReadyReadStdout();
	void onReadyReadStderr();
	void onFinished(int exitCode, QProcess::ExitStatus exitStatus);
	void onErrorOccurred(QProcess::ProcessError error);

private:
	QProcess* m_process;
	QString m_mp3Path;      // 正在处理的 MP3 路径
	QString m_baseName;     // 歌曲基础名（从文件名提取）
	QString m_projectRoot;  // 项目根目录路径
};

#endif
