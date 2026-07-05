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

	/* 计算项目根目录 */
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

	/* 构建Python脚本路径 */
	QString scriptPath = m_projectRoot + "/scripts/analyzer.py";

	/* 检查脚本是否存在 */
	if (!QFile::exists(scriptPath)) {
		emit generationFailed("Script not found: " + scriptPath);
		return;
	}

	/* 设置环境变量 */
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
	env.insert("KMP_DUPLICATE_LIB_OK", "TRUE");
	m_process->setProcessEnvironment(env);

	QStringList args;
	args << scriptPath << "--audio_path" << mp3Path;

	qDebug() << "[ChartGenerator] Starting: python" << args;

	m_process->start("python", args);
}

void ChartGenerator::cancel() {
	if (m_process->state() != QProcess::NotRunning) {
		m_process->kill();
		m_process->waitForFinished(3000);
		emit progressUpdate("--- Canceled ---");
	}
}

bool ChartGenerator::isRunning() const {
	return m_process->state() != QProcess::NotRunning;
}

void ChartGenerator::onReadyReadStdout() {
	/* 逐行读取转发 */
	while (m_process->canReadLine()) {
		QByteArray line = m_process->readLine();
		QString text = QString::fromUtf8(line).trimmed();
		if (!text.isEmpty()) {
			emit progressUpdate(text);
		}
	}
}

void ChartGenerator::onReadyReadStderr() {
	// MergedChannels
}

void ChartGenerator::onFinished(int exitCode, QProcess::ExitStatus exitStatus) {
	if (exitStatus == QProcess::CrashExit) {
		emit generationFailed("Process crashed. Retry.");
		return;
	}

	if (exitCode != 0) {
		emit generationFailed(
			QString("Script error (code: %1)\nCheck log above.")
			.arg(exitCode));
		return;
	}

	/* 验证文件生成 */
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
		emit generationFailed("Output files missing. Check log.");
		return;
	}

	emit progressUpdate("--- Analysis Complete ---");
	emit generationComplete(m_baseName);
}

void ChartGenerator::onErrorOccurred(QProcess::ProcessError error) {
	QString msg;
	switch (error) {
	case QProcess::FailedToStart:
		msg = "Python not found. Install Python 3\n"
		      "Download: https://www.python.org/downloads/";
		break;
	case QProcess::Timedout:
		msg = "Timed out. Retry.";
		break;
	default:
		msg = "Unknown error (type: " + QString::number(error) + ")";
		break;
	}
	emit generationFailed(msg);
}
