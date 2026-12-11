#include "backend/ProcessRunner.h"

#include <QRegularExpression>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace
{
const QRegularExpression ansiEscapePattern(QStringLiteral("\\x1B\\[[0-9;?]*[A-Za-z]"));

QString stripAnsi(QString text)
{
    text.replace(ansiEscapePattern, QString());
    text.remove(QLatin1Char('\r'));
    return text;
}

QString describeErrno()
{
    return QString::fromLocal8Bit(std::strerror(errno));
}
}

ProcessRunner::ProcessRunner(QObject *parent)
    : QObject(parent)
{
    m_timeoutTimer.setSingleShot(true);
    connect(&m_timeoutTimer, &QTimer::timeout, this, &ProcessRunner::expireTimeout);
    connect(&m_process, &QProcess::finished, this, &ProcessRunner::handleFinished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            handleStartFailure(m_process.errorString());
        }
    });
}

ProcessRunner::~ProcessRunner()
{
    closeTerminal();
}

void ProcessRunner::start(const QString &program, const QStringList &arguments, const QProcessEnvironment &environment, int timeoutMilliseconds)
{
    m_timedOut = false;
    m_cancelled = false;
    m_finishedDelivered = false;

    const int masterDescriptor = posix_openpt(O_RDWR | O_NOCTTY);
    if (masterDescriptor < 0) {
        handleStartFailure(QStringLiteral("Could not open pseudo terminal: %1").arg(describeErrno()));
        return;
    }
    if (grantpt(masterDescriptor) != 0 || unlockpt(masterDescriptor) != 0) {
        const QString errorText = QStringLiteral("Could not prepare pseudo terminal: %1").arg(describeErrno());
        ::close(masterDescriptor);
        handleStartFailure(errorText);
        return;
    }
    const char *slaveName = ptsname(masterDescriptor);
    if (!slaveName) {
        ::close(masterDescriptor);
        handleStartFailure(QStringLiteral("Could not resolve pseudo terminal slave"));
        return;
    }
    const QByteArray slavePath(slaveName);
    ::fcntl(masterDescriptor, F_SETFD, FD_CLOEXEC);
    m_masterDescriptor = masterDescriptor;

    m_process.setProcessEnvironment(environment);
    m_process.setProcessChannelMode(QProcess::SeparateChannels);
    m_process.setChildProcessModifier([slavePath]() {
        const int slaveDescriptor = ::open(slavePath.constData(), O_RDWR | O_NOCTTY);
        if (slaveDescriptor < 0) {
            _exit(127);
        }
        ::dup2(slaveDescriptor, STDIN_FILENO);
        if (slaveDescriptor != STDIN_FILENO) {
            ::close(slaveDescriptor);
        }
    });

    if (timeoutMilliseconds > 0) {
        m_timeoutTimer.start(timeoutMilliseconds);
    }
    m_process.start(program, arguments);
}

void ProcessRunner::cancel()
{
    m_cancelled = true;
    if (m_process.state() == QProcess::NotRunning) {
        deliver(Outcome());
        return;
    }
    m_process.kill();
}

bool ProcessRunner::isRunning() const
{
    return m_process.state() != QProcess::NotRunning;
}

void ProcessRunner::deliver(Outcome outcome)
{
    if (m_finishedDelivered) {
        return;
    }
    m_finishedDelivered = true;
    m_timeoutTimer.stop();
    closeTerminal();
    outcome.timedOut = m_timedOut;
    outcome.cancelled = m_cancelled;
    emit finished(outcome);
}

void ProcessRunner::handleFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Outcome outcome;
    outcome.exitCode = exitCode;
    outcome.crashed = exitStatus == QProcess::CrashExit;
    outcome.standardOutput = stripAnsi(QString::fromUtf8(m_process.readAllStandardOutput()));
    outcome.standardError = stripAnsi(QString::fromUtf8(m_process.readAllStandardError()));
    deliver(outcome);
}

void ProcessRunner::handleStartFailure(const QString &errorText)
{
    Outcome outcome;
    outcome.startFailed = true;
    outcome.startErrorText = errorText;
    deliver(outcome);
}

void ProcessRunner::expireTimeout()
{
    if (m_process.state() == QProcess::NotRunning) {
        return;
    }
    m_timedOut = true;
    m_process.kill();
}

void ProcessRunner::closeTerminal()
{
    if (m_masterDescriptor >= 0) {
        ::close(m_masterDescriptor);
        m_masterDescriptor = -1;
    }
}
