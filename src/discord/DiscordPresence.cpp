#include "discord/DiscordPresence.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrl>
#include <QUuid>

#include <algorithm>
#include <cmath>

namespace
{
constexpr qint32 HandshakeOpcode = 0;
constexpr qint32 FrameOpcode = 1;
constexpr qint32 CloseOpcode = 2;
constexpr qint32 PingOpcode = 3;
constexpr qint32 PongOpcode = 4;
constexpr qsizetype HeaderBytes = 8;
constexpr qint32 MaximumPayloadBytes = 1024 * 1024;
constexpr int IpcIndexCount = 10;
constexpr int RetryIntervalMilliseconds = 15000;
constexpr int CoalesceMilliseconds = 250;
constexpr int MinimumSendIntervalMilliseconds = 4500;
constexpr int ShutdownFlushMilliseconds = 500;
constexpr double DriftToleranceSeconds = 3.0;
constexpr double DurationToleranceSeconds = 1.0;
constexpr qsizetype DiscordTextLimit = 128;
constexpr qsizetype ButtonLabelLimit = 32;

const QString activityButtonLabel = QStringLiteral("Get Ani-Desk Now!");
const QString activityButtonUrl = QStringLiteral("https://github.com/infectedwarelol/Ani-Desk");

QStringList ipcCandidates()
{
    QStringList candidates;
#ifdef Q_OS_WIN
    for (int index = 0; index < IpcIndexCount; ++index) {
        candidates.append(QStringLiteral("discord-ipc-%1").arg(index));
    }
#else
    const QStringList bases{
        qEnvironmentVariable("XDG_RUNTIME_DIR"),
        qEnvironmentVariable("TMPDIR"),
        qEnvironmentVariable("TMP"),
        qEnvironmentVariable("TEMP"),
        QStringLiteral("/tmp"),
    };
    const QStringList subdirectories{
        QString(),
        QStringLiteral("app/com.discordapp.Discord/"),
        QStringLiteral("snap.discord/"),
        QStringLiteral(".flatpak/dev.vencord.Vesktop/xdg-run/"),
    };
    for (const QString &base : bases) {
        if (base.isEmpty()) {
            continue;
        }
        for (const QString &subdirectory : subdirectories) {
            for (int index = 0; index < IpcIndexCount; ++index) {
                const QString path = QDir(base).filePath(subdirectory + QStringLiteral("discord-ipc-%1").arg(index));
                if (!candidates.contains(path)) {
                    candidates.append(path);
                }
            }
        }
    }
#endif
    return candidates;
}

double sanitizedSeconds(double seconds)
{
    return std::isfinite(seconds) && seconds > 0.0 ? seconds : 0.0;
}

bool isHttpsUrl(const QString &text)
{
    const QUrl url(text);
    return url.isValid() && url.scheme() == QLatin1String("https") && !url.host().isEmpty();
}

QString presenceState(const QString &episode, const QString &episodeTitle, bool paused)
{
    const QString body = episodeTitle.isEmpty()
        ? QStringLiteral("Episode %1").arg(episode)
        : QStringLiteral("Episode %1 · %2").arg(episode, episodeTitle);
    const QString suffix = paused ? QStringLiteral(" · Paused") : QString();
    return body.left(DiscordTextLimit - suffix.size()) + suffix;
}

QByteArray setActivityCommand(QJsonObject args)
{
    args.insert(QStringLiteral("pid"), static_cast<qint64>(QCoreApplication::applicationPid()));
    const QJsonObject command{
        {QStringLiteral("cmd"), QStringLiteral("SET_ACTIVITY")},
        {QStringLiteral("args"), args},
        {QStringLiteral("nonce"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
    };
    return QJsonDocument(command).toJson(QJsonDocument::Compact);
}
}

DiscordPresence::DiscordPresence(QObject *parent)
    : QObject(parent)
    , m_clientId(QString::fromUtf8(ANI_DESK_DISCORD_CLIENT_ID))
{
    m_retryTimer.setInterval(RetryIntervalMilliseconds);
    m_sendTimer.setSingleShot(true);

    connect(&m_retryTimer, &QTimer::timeout, this, &DiscordPresence::handleRetryTimeout);
    connect(&m_sendTimer, &QTimer::timeout, this, &DiscordPresence::sendPresence);
    connect(&m_socket, &QLocalSocket::connected, this, &DiscordPresence::handleSocketConnected);
    connect(&m_socket, &QLocalSocket::disconnected, this, &DiscordPresence::resetConnection);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, &DiscordPresence::handleSocketError);
    connect(&m_socket, &QLocalSocket::readyRead, this, &DiscordPresence::handleReadyRead);
}

DiscordPresence::~DiscordPresence()
{
    if (m_state == ConnectionState::Ready) {
        writeFrame(FrameOpcode, setActivityCommand(QJsonObject()));
        m_socket.waitForBytesWritten(ShutdownFlushMilliseconds);
    }
    m_socket.disconnectFromServer();
}

void DiscordPresence::setEnabled(bool enabled)
{
    if (enabled == m_enabled) {
        return;
    }
    m_enabled = enabled;
    if (enabled) {
        requestConnection();
        return;
    }
    m_retryTimer.stop();
    m_sendTimer.stop();
    if (m_state == ConnectionState::Ready) {
        writeFrame(FrameOpcode, setActivityCommand(QJsonObject()));
    }
    disconnectSocket();
}

void DiscordPresence::showPlayback(const QString &animeTitle, const QString &episode, const QString &episodeTitle, const QString &imageUrl, double positionSeconds, double durationSeconds, bool paused)
{
    m_playback = Playback{animeTitle, episode, episodeTitle, imageUrl, sanitizedSeconds(positionSeconds), sanitizedSeconds(durationSeconds), paused};
    m_hasPlayback = true;
    m_playbackClock.restart();
    if (!m_enabled) {
        return;
    }
    if (m_state == ConnectionState::Ready) {
        if (hasPendingChange()) {
            scheduleSend();
        }
        return;
    }
    requestConnection();
}

void DiscordPresence::clear()
{
    m_hasPlayback = false;
    m_retryTimer.stop();
    if (m_state == ConnectionState::Ready && hasPendingChange()) {
        scheduleSend();
    }
}

bool DiscordPresence::wantsConnection() const
{
    return m_enabled && m_hasPlayback && !m_clientId.isEmpty();
}

bool DiscordPresence::hasPendingChange() const
{
    if (!m_sent) {
        return m_hasPlayback;
    }
    if (!m_hasPlayback) {
        return true;
    }
    const Playback &sent = *m_sent;
    if (sent.animeTitle != m_playback.animeTitle || sent.episode != m_playback.episode || sent.episodeTitle != m_playback.episodeTitle
        || sent.imageUrl != m_playback.imageUrl || sent.paused != m_playback.paused) {
        return true;
    }
    if (std::abs(sent.durationSeconds - m_playback.durationSeconds) > DurationToleranceSeconds) {
        return true;
    }
    const double expectedPosition = sent.paused ? sent.positionSeconds : sent.positionSeconds + m_sentClock.elapsed() / 1000.0;
    return std::abs(estimatedPosition() - expectedPosition) > DriftToleranceSeconds;
}

double DiscordPresence::estimatedPosition() const
{
    if (m_playback.paused) {
        return m_playback.positionSeconds;
    }
    return m_playback.positionSeconds + m_playbackClock.elapsed() / 1000.0;
}

QJsonObject DiscordPresence::activityFor(const Playback &playback) const
{
    QJsonObject activity{
        {QStringLiteral("type"), 3},
        {QStringLiteral("details"), playback.animeTitle.left(DiscordTextLimit)},
        {QStringLiteral("state"), presenceState(playback.episode, playback.episodeTitle, playback.paused)},
    };
    if (isHttpsUrl(playback.imageUrl)) {
        activity.insert(QStringLiteral("assets"), QJsonObject{
            {QStringLiteral("large_image"), playback.imageUrl},
            {QStringLiteral("large_text"), playback.animeTitle.left(DiscordTextLimit)},
        });
    }
    if (!playback.paused && playback.durationSeconds > 0.0) {
        const qint64 startSeconds = QDateTime::currentSecsSinceEpoch() - static_cast<qint64>(playback.positionSeconds);
        activity.insert(QStringLiteral("timestamps"), QJsonObject{
            {QStringLiteral("start"), startSeconds},
            {QStringLiteral("end"), startSeconds + static_cast<qint64>(playback.durationSeconds)},
        });
    }
    activity.insert(QStringLiteral("buttons"), QJsonArray{
        QJsonObject{
            {QStringLiteral("label"), activityButtonLabel.left(ButtonLabelLimit)},
            {QStringLiteral("url"), activityButtonUrl},
        },
    });
    return activity;
}

void DiscordPresence::requestConnection()
{
    if (!wantsConnection() || m_state != ConnectionState::Disconnected || m_retryTimer.isActive()) {
        return;
    }
    m_retryTimer.start();
    startCandidateSearch();
}

void DiscordPresence::startCandidateSearch()
{
    m_candidates = ipcCandidates();
    m_candidateIndex = 0;
    tryNextCandidate();
}

void DiscordPresence::tryNextCandidate()
{
    if (m_candidateIndex >= m_candidates.size()) {
        m_state = ConnectionState::Disconnected;
        return;
    }
    m_state = ConnectionState::Connecting;
    m_socket.connectToServer(m_candidates.at(m_candidateIndex++));
}

void DiscordPresence::handleSocketConnected()
{
    m_state = ConnectionState::Handshaking;
    const QJsonObject handshake{
        {QStringLiteral("v"), 1},
        {QStringLiteral("client_id"), m_clientId},
    };
    writeFrame(HandshakeOpcode, QJsonDocument(handshake).toJson(QJsonDocument::Compact));
}

void DiscordPresence::handleSocketError()
{
    if (m_state == ConnectionState::Connecting) {
        tryNextCandidate();
        return;
    }
    m_socket.abort();
    resetConnection();
}

void DiscordPresence::handleReadyRead()
{
    m_buffer.append(m_socket.readAll());
    while (m_buffer.size() >= HeaderBytes) {
        QDataStream header(m_buffer.left(HeaderBytes));
        header.setByteOrder(QDataStream::LittleEndian);
        qint32 opcode = 0;
        qint32 payloadLength = 0;
        header >> opcode >> payloadLength;
        if (payloadLength < 0 || payloadLength > MaximumPayloadBytes) {
            m_socket.abort();
            resetConnection();
            return;
        }
        const qsizetype frameBytes = HeaderBytes + payloadLength;
        if (m_buffer.size() < frameBytes) {
            return;
        }
        const QByteArray payload = m_buffer.mid(HeaderBytes, payloadLength);
        m_buffer.remove(0, frameBytes);
        handleFrame(opcode, payload);
    }
}

void DiscordPresence::handleFrame(qint32 opcode, const QByteArray &payload)
{
    switch (opcode) {
    case FrameOpcode:
        handleDispatch(payload);
        break;
    case CloseOpcode:
        m_socket.disconnectFromServer();
        resetConnection();
        break;
    case PingOpcode:
        writeFrame(PongOpcode, payload);
        break;
    default:
        break;
    }
}

void DiscordPresence::handleDispatch(const QByteArray &payload)
{
    const QJsonObject message = QJsonDocument::fromJson(payload).object();
    if (m_state != ConnectionState::Handshaking
        || message.value(QStringLiteral("cmd")).toString() != QLatin1String("DISPATCH")
        || message.value(QStringLiteral("evt")).toString() != QLatin1String("READY")) {
        return;
    }
    m_state = ConnectionState::Ready;
    m_retryTimer.stop();
    if (hasPendingChange()) {
        scheduleSend();
    }
}

void DiscordPresence::handleRetryTimeout()
{
    if (!wantsConnection()) {
        m_retryTimer.stop();
        return;
    }
    if (m_state == ConnectionState::Disconnected) {
        startCandidateSearch();
    }
}

void DiscordPresence::scheduleSend()
{
    if (m_sendTimer.isActive()) {
        return;
    }
    int delayMilliseconds = CoalesceMilliseconds;
    if (m_sentClock.isValid()) {
        const int remaining = MinimumSendIntervalMilliseconds - static_cast<int>(m_sentClock.elapsed());
        delayMilliseconds = std::max(delayMilliseconds, remaining);
    }
    m_sendTimer.start(delayMilliseconds);
}

void DiscordPresence::sendPresence()
{
    if (m_state != ConnectionState::Ready || !hasPendingChange()) {
        return;
    }
    QJsonObject args;
    if (m_hasPlayback) {
        Playback snapshot = m_playback;
        snapshot.positionSeconds = estimatedPosition();
        args.insert(QStringLiteral("activity"), activityFor(snapshot));
        m_sent = snapshot;
    } else {
        m_sent.reset();
    }
    writeFrame(FrameOpcode, setActivityCommand(args));
    m_sentClock.restart();
}

void DiscordPresence::writeFrame(qint32 opcode, const QByteArray &payload)
{
    QByteArray frame;
    QDataStream stream(&frame, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << opcode << static_cast<qint32>(payload.size());
    frame.append(payload);
    m_socket.write(frame);
}

void DiscordPresence::resetConnection()
{
    m_buffer.clear();
    m_sent.reset();
    m_sendTimer.stop();
    m_state = ConnectionState::Disconnected;
    if (wantsConnection()) {
        m_retryTimer.start();
    }
}

void DiscordPresence::disconnectSocket()
{
    m_socket.disconnectFromServer();
    resetConnection();
}
