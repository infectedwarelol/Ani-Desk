#pragma once

#include <QObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QTimer>

class ProcessRunner final : public QObject
{
    Q_OBJECT

public:
    struct Outcome
    {
        bool startFailed = false;
        bool timedOut = false;
        bool crashed = false;
        bool cancelled = false;
        int exitCode = -1;
        QString startErrorText;
        QString standardOutput;
        QString standardError;
    };

    explicit ProcessRunner(QObject *parent = nullptr);
    ~ProcessRunner() override;

    void start(const QString &program, const QStringList &arguments, const QProcessEnvironment &environment, int timeoutMilliseconds, const QString &workingDirectory = QString());
    void cancel();
    bool isRunning() const;

signals:
    void finished(const ProcessRunner::Outcome &outcome);

private:
    void deliver(Outcome outcome);
    void handleFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void handleStartFailure(const QString &errorText);
    void expireTimeout();
    bool attachTerminal();
    void killProcessGroup();
    void closeTerminal();

    QProcess m_process;
    QTimer m_timeoutTimer;
    int m_masterDescriptor = -1;
    bool m_timedOut = false;
    bool m_cancelled = false;
    bool m_finishedDelivered = true;
};
