#include "backend/ProcessRunner.h"

#include <QRegularExpression>

#include <cstdlib>

#ifndef Q_OS_WIN
#include <cerrno>
#include <cstring>
#include <csignal>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace
{
const QRegularExpression ansiEscapePattern(QStringLiteral("\\x1B\\[[0-9;?]*[A-Za-z]"));

QString stripAnsi(QString text)
{
    text.replace(ansiEscapePattern, QString());
    text.remove(QLatin1Char('\r'));
    return text;
}

#ifndef Q_OS_WIN
QString describeErrno()
{
    return QString::fromLocal8Bit(std::strerror(errno));
}
#endif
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
    killProcessGroup();
    m_process.waitForFinished(1000);
    closeTerminal();
}

void ProcessRunner::start(const QString &program, const QStringList &arguments, const QProcessEnvironment &environment, int timeoutMilliseconds, const QString &workingDirectory)
{
    if (isRunning()) {
        cancel();
        m_process.waitForFinished(1000);
    }
    m_timedOut = false;
    m_cancelled = false;
    m_finishedDelivered = false;

    if (!attachTerminal()) {
        return;
    }

    m_process.setProcessEnvironment(environment);
    m_process.setProcessChannelMode(QProcess::SeparateChannels);
    if (!workingDirectory.isEmpty()) {
        m_process.setWorkingDirectory(workingDirectory);
    }
    if (timeoutMilliseconds > 0) {
        m_timeoutTimer.start(timeoutMilliseconds);
    }
    m_process.start(program, arguments);
#ifdef Q_OS_WIN
    m_process.closeWriteChannel();
#endif
}

void ProcessRunner::cancel()
{
    m_cancelled = true;
    if (m_process.state() == QProcess::NotRunning) {
        deliver(Outcome());
        return;
    }
    killProcessGroup();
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
    killProcessGroup();
}

bool ProcessRunner::attachTerminal()
{
#ifdef Q_OS_WIN
    return true;
#else
    const int masterDescriptor = posix_openpt(O_RDWR | O_NOCTTY);
    if (masterDescriptor < 0) {
        handleStartFailure(QStringLiteral("Could not open pseudo terminal: %1").arg(describeErrno()));
        return false;
    }
    if (grantpt(masterDescriptor) != 0 || unlockpt(masterDescriptor) != 0) {
        const QString errorText = QStringLiteral("Could not prepare pseudo terminal: %1").arg(describeErrno());
        ::close(masterDescriptor);
        handleStartFailure(errorText);
        return false;
    }
    const char *slaveName = ptsname(masterDescriptor);
    if (!slaveName) {
        ::close(masterDescriptor);
        handleStartFailure(QStringLiteral("Could not resolve pseudo terminal slave"));
        return false;
    }
    const QByteArray slavePath(slaveName);
    ::fcntl(masterDescriptor, F_SETFD, FD_CLOEXEC);
    m_masterDescriptor = masterDescriptor;

    m_process.setChildProcessModifier([slavePath]() {
        ::setsid();
        const int slaveDescriptor = ::open(slavePath.constData(), O_RDWR | O_NOCTTY);
        if (slaveDescriptor < 0) {
            _exit(127);
        }
        ::dup2(slaveDescriptor, STDIN_FILENO);
        if (slaveDescriptor != STDIN_FILENO) {
            ::close(slaveDescriptor);
        }
    });
    return true;
#endif
}

void ProcessRunner::killProcessGroup()
{
    const qint64 processId = m_process.processId();
    if (processId <= 0 || m_process.state() == QProcess::NotRunning) {
        return;
    }
#ifdef Q_OS_WIN
    constexpr int taskkillTimeoutMilliseconds = 2000;
    QProcess taskkill;
    taskkill.start(QStringLiteral("taskkill"), {QStringLiteral("/T"), QStringLiteral("/F"), QStringLiteral("/PID"), QString::number(processId)});
    taskkill.waitForFinished(taskkillTimeoutMilliseconds);
#else
    ::kill(-static_cast<pid_t>(processId), SIGKILL);
#endif
    m_process.kill();
}

void ProcessRunner::closeTerminal()
{
#ifndef Q_OS_WIN
    if (m_masterDescriptor >= 0) {
        ::close(m_masterDescriptor);
        m_masterDescriptor = -1;
    }
#endif
}
