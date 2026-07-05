#include "ChartGenerator.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QDebug>

ChartGenerator::ChartGenerator(QObject* parent)
	: QObject(parent)
{
	m_process = new QProcess(this);

	/* 合并 stdout 和 stderr 到 stdout，方便统一处理 */
	m_process->setProcessChannelMode(QProcess::MergedChannels);

	connect(m_process, &QProcess::readyReadStandardOutput,
		this, &ChartGenerator::onReadyReadStdout);
	connect(m_process, &QProcess::finished,
		this, &ChartGenerator::onFinished);
	connect(m_process, &QProcess::errorOccurred,
		this, &ChartGenerator::onErrorOccurred);

	/* 计算项目根目录（从 exe 向上 3 级） */
	QString exeDir = QCoreApplication::applicationDirPath();
	m_projectRoot = QDir::cleanPath(exeDir + "/../../..");
}

ChartGenerator::~ChartGenerator() {
	if (m_process->state() != QProcess::NotRunning) {
		m_process->kill();
		m_process->waitForFinished(3000);
	}
}

void ChartGenerator::generate(const QString& mp3Path) {
	/* 如果正在运行则先取消 */
	if (m_process->state() != QProcess::NotRunning) {
		cancel();
	}

	m_mp3Path = mp3Path;

	/* 从文件名提取基础名 */
	QFileInfo fi(mp3Path);
	m_baseName = fi.completeBaseName();  // "SongName" from "SongName.mp3"

	/* 构建 Python 脚本路径 */
	QString scriptPath = m_projectRoot + "/scripts/analyzer.py";

	/* 检查脚本是否存在 */
	if (!QFile::exists(scriptPath)) {
		emit generationFailed("未找到分析脚本: " + scriptPath);
		return;
	}

	/* 设置环境变量（修复 Windows OpenMP 冲突） */
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
	env.insert("KMP_DUPLICATE_LIB_OK", "TRUE");
	m_process->setProcessEnvironment(env);

	/* 启动 Python 进程 */
	QStringList args;
	args << scriptPath << "--audio_path" << mp3Path;

	qDebug() << "[ChartGenerator] Starting: python" << args;

	m_process->start("python", args);
}

void ChartGenerator::cancel() {
	if (m_process->state() != QProcess::NotRunning) {
		m_process->kill();
		m_process->waitForFinished(3000);
		emit progressUpdate("--- 已取消 ---");
	}
}

bool ChartGenerator::isRunning() const {
	return m_process->state() != QProcess::NotRunning;
}

void ChartGenerator::onReadyReadStdout() {
	/* 逐行读取输出并转发 */
	while (m_process->canReadLine()) {
		QByteArray line = m_process->readLine();
		QString text = QString::fromUtf8(line).trimmed();
		if (!text.isEmpty()) {
			emit progressUpdate(text);
		}
	}
}

void ChartGenerator::onReadyReadStderr() {
	// MergedChannels 模式下不需要单独处理
}

void ChartGenerator::onFinished(int exitCode, QProcess::ExitStatus exitStatus) {
	if (exitStatus == QProcess::CrashExit) {
		emit generationFailed("分析进程意外崩溃，请重试");
		return;
	}

	if (exitCode != 0) {
		emit generationFailed(
			QString("分析脚本返回错误 (错误码: %1)\n请检查上方日志了解详情")
			.arg(exitCode));
		return;
	}

	/* 验证输出文件是否生成 */
	QString dataDir = m_projectRoot + "/assets/data";
	static const QStringList diffs = {"BASIC", "ADVANCED", "EXPERT", "MASTER", "REMASTER"};
	bool allExist = true;
	for (const QString& d : diffs) {
		QString path = dataDir + "/" + m_baseName + "_" + d + "_data.json";
		if (!QFile::exists(path)) {
			allExist = false;
			qWarning() << "[ChartGenerator] Missing output:" << path;
		}
	}

	if (!allExist) {
		emit generationFailed("分析完成但未生成完整的关卡文件，请检查上方日志");
		return;
	}

	emit progressUpdate("--- 分析完成 ---");
	emit generationComplete(m_baseName);
}

void ChartGenerator::onErrorOccurred(QProcess::ProcessError error) {
	QString msg;
	switch (error) {
	case QProcess::FailedToStart:
		msg = "未找到 Python，请安装 Python 3\n"
		      "下载地址: https://www.python.org/downloads/";
		break;
	case QProcess::Timedout:
		msg = "分析超时，请重试";
		break;
	default:
		msg = "分析过程发生未知错误 (错误类型: " + QString::number(error) + ")";
		break;
	}
	emit generationFailed(msg);
}
