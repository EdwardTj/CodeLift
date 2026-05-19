#include "CompilerRunner.h"
#include "core/AppConfig.h"

#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QFile>
#include <QDebug>

CompilerRunner::CompilerRunner(QObject* parent) : QObject(parent) {
    auto& cfg = AppConfig::instance();
    m_compiler = cfg.compilerPath();
    m_cppStandard = cfg.cppStandard();
    m_runTimeoutMs = cfg.runTimeoutMs();
    m_outputMaxBytes = cfg.outputMaxBytes();

    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout, this, &CompilerRunner::onRunTimeout);
}

void CompilerRunner::setCompiler(const QString& cmd)       { m_compiler = cmd; }
void CompilerRunner::setCppStandard(const QString& std)    { m_cppStandard = std; }
void CompilerRunner::setRunTimeoutMs(int ms)               { m_runTimeoutMs = ms; }
void CompilerRunner::setOutputMaxBytes(int bytes)          { m_outputMaxBytes = bytes; }

void CompilerRunner::run(const QString& code, const QString& stdinData) {
    stop();

    m_stdinData = stdinData;

    m_tmpDir = QTemporaryDir();
    if (!m_tmpDir.isValid()) {
        emit compileFinished(false, "无法创建临时目录");
        return;
    }

    m_sourcePath = m_tmpDir.filePath("main.cpp");
#ifdef Q_OS_WIN
    m_execPath = m_tmpDir.filePath("main.exe");
#else
    m_execPath = m_tmpDir.filePath("main");
#endif

    QFile srcFile(m_sourcePath);
    if (!srcFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit compileFinished(false, "无法写入源文件");
        return;
    }
    srcFile.write(code.toUtf8());
    srcFile.close();

    startCompile();
}

void CompilerRunner::stop() {
    if (m_compileProcess) {
        m_compileProcess->kill();
        m_compileProcess->waitForFinished(1000);
        m_compileProcess->deleteLater();
        m_compileProcess = nullptr;
    }
    if (m_runProcess) {
        m_runProcess->kill();
        m_runProcess->waitForFinished(1000);
        m_runProcess->deleteLater();
        m_runProcess = nullptr;
    }
    m_timeoutTimer->stop();
}

void CompilerRunner::startCompile() {
    emit compileStarted();

    m_compileProcess = new QProcess(this);
    connect(m_compileProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &CompilerRunner::onCompileFinished);

    QStringList args;
    args << "-std=" + m_cppStandard
         << "-Wall"
         << m_sourcePath
         << "-o" << m_execPath;

    m_compileProcess->start(m_compiler, args);
}

void CompilerRunner::onCompileFinished(int exitCode, QProcess::ExitStatus status) {
    Q_UNUSED(status)

    QString stderrOutput = m_compileProcess->readAllStandardError();
    m_compileProcess->deleteLater();
    m_compileProcess = nullptr;

    if (exitCode != 0) {
        emit compileFinished(false, stderrOutput);
        return;
    }

    emit compileFinished(true, QString());
    startExecute();
}

void CompilerRunner::startExecute() {
    emit runStarted();

    m_runProcess = new QProcess(this);
    connect(m_runProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &CompilerRunner::onRunFinished);

    m_runProcess->start(m_execPath, QStringList{});
    if (!m_stdinData.isEmpty()) {
        m_runProcess->write(m_stdinData.toUtf8());
        m_runProcess->closeWriteChannel();
    }
    m_timeoutTimer->start(m_runTimeoutMs);
}

void CompilerRunner::onRunFinished(int exitCode, QProcess::ExitStatus status) {
    Q_UNUSED(status)
    m_timeoutTimer->stop();

    QByteArray stdoutRaw = m_runProcess->readAllStandardOutput();
    QByteArray stderrRaw = m_runProcess->readAllStandardError();

    if (stdoutRaw.size() > m_outputMaxBytes)
        stdoutRaw.truncate(m_outputMaxBytes);

    QString stdoutData = QString::fromUtf8(stdoutRaw);
    QString stderrData = QString::fromUtf8(stderrRaw);

    m_runProcess->deleteLater();
    m_runProcess = nullptr;

    emit runFinished(exitCode, stdoutData, stderrData);
}

void CompilerRunner::onRunTimeout() {
    m_timeoutTimer->stop();
    if (m_runProcess) {
        disconnect(m_runProcess, nullptr, this, nullptr);
        m_runProcess->kill();
        m_runProcess->deleteLater();
        m_runProcess = nullptr;
    }
    emit runTimedOut();
}
