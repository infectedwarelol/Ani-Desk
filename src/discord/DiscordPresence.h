#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <optional>

class DiscordPresence final : public QObject
{
    Q_OBJECT

public:
    explicit DiscordPresence(QObject *parent = nullptr);
    ~DiscordPresence() override;

    void setEnabled(bool enabled);
    void showPlayback(const QString &animeTitle, const QString &episode, const QString &episodeTitle, const QString &imageUrl, double positionSeconds, double durationSeconds, bool paused);
    void clear();

private:
    enum class ConnectionState { Disconnected, Connecting, Handshaking, Ready };

    struct Playback
    {
        QString animeTitle;
        QString episode;
        QString episodeTitle;
        QString imageUrl;
        double positionSeconds = 0.0;
        double durationSeconds = 0.0;
        bool paused = false;
    };

    bool wantsConnection() const;
    bool hasPendingChange() const;
    double estimatedPosition() const;
    QJsonObject activityFor(const Playback &playback) const;
    void requestConnection();
    void startCandidateSearch();
    void tryNextCandidate();
    void handleSocketConnected();
    void handleSocketError();
    void handleReadyRead();
    void handleFrame(qint32 opcode, const QByteArray &payload);
    void handleDispatch(const QByteArray &payload);
    void handleRetryTimeout();
    void scheduleSend();
    void sendPresence();
    void writeFrame(qint32 opcode, const QByteArray &payload);
    void resetConnection();
    void disconnectSocket();

    QLocalSocket m_socket;
    QByteArray m_buffer;
    QStringList m_candidates;
    qsizetype m_candidateIndex = 0;
    QTimer m_retryTimer;
    QTimer m_sendTimer;
    QElapsedTimer m_playbackClock;
    QElapsedTimer m_sentClock;
    QString m_clientId;
    ConnectionState m_state = ConnectionState::Disconnected;
    Playback m_playback;
    std::optional<Playback> m_sent;
    bool m_enabled = false;
    bool m_hasPlayback = false;
};
