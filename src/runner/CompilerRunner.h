#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QTemporaryDir>

class CompilerRunner : public QObject {
    Q_OBJECT

public:
    explicit CompilerRunner(QObject* parent = nullptr);

    void setCompiler(const QString& cmd);
    void setCppStandard(const QString& std);
    void setRunTimeoutMs(int ms);
    void setOutputMaxBytes(int bytes);

public slots:
    void run(const QString& code, const QString& stdinData = QString());
    void stop();

signals:
    void compileStarted();
    void compileFinished(bool success, const QString& errorOutput);
    void runStarted();
    void runFinished(int exitCode, const QString& stdoutData, const QString& stderrData);
    void runTimedOut();

private slots:
    void onCompileFinished(int exitCode, QProcess::ExitStatus status);
    void onRunFinished(int exitCode, QProcess::ExitStatus status);
    void onRunTimeout();

private:
    void startCompile();
    void startExecute();

    QString m_compiler = "g++";
    QString m_cppStandard = "c++17";
    int m_runTimeoutMs = 3000;
    int m_outputMaxBytes = 65536;

    QProcess* m_compileProcess = nullptr;
    QProcess* m_runProcess = nullptr;

    QString m_sourcePath;
    QString m_execPath;
    QString m_stdinData;
    QTimer* m_timeoutTimer = nullptr;
    QTemporaryDir m_tmpDir;
};
