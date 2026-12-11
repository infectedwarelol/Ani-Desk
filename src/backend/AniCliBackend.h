#pragma once

#include "backend/ProcessRunner.h"

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantMap>

#include <functional>

class MpvIpcWatcher;

struct AniCliError
{
    QString kind;
    QString title;
    QString message;
    QString standardError;

    QVariantMap toVariantMap() const;
};

struct SearchEntry
{
    int index = 0;
    QString title;
};

struct AniCliOptions
{
    QString mode;
    QString quality;
    bool skipIntro = false;
    double startSeconds = 0.0;
    double subtitleDelaySeconds = 0.0;
};

class AniCliBackend final : public QObject
{
    Q_OBJECT

public:
    explicit AniCliBackend(QObject *parent = nullptr);
    ~AniCliBackend() override;

    void searchAnime(const QString &query, const AniCliOptions &options);
    void listEpisodes(const QString &query, int index, const AniCliOptions &options);
    void playEpisode(const QString &query, int index, const QString &episode, const AniCliOptions &options);
    void cancel();

signals:
    void searchCompleted(const QList<SearchEntry> &entries);
    void episodesCompleted(const QStringList &episodes);
    void playbackStarted();
    void playbackEnded(double positionSeconds, double durationSeconds);
    void subtitleDelayChanged(double subtitleDelaySeconds);
    void playbackStateChanged(double positionSeconds, double durationSeconds, bool paused);
    void failed(const AniCliError &error);

private:
    using OutcomeHandler = std::function<void(const ProcessRunner::Outcome &)>;

    bool requireBinary();
    bool requireQuery(const QString &query);
    QString nextCapturePath();
    QProcessEnvironment buildEnvironment(const AniCliOptions &options, const QString &capturePath, const QString &playerFlags) const;
    void launch(const QStringList &arguments, const QString &capturePath, const QProcessEnvironment &environment, int timeoutMilliseconds, OutcomeHandler handler);
    void handleSearchOutcome(const ProcessRunner::Outcome &outcome, const QString &capturePath, const QString &query);
    void handleEpisodesOutcome(const ProcessRunner::Outcome &outcome, const QString &capturePath);
    void handlePlaybackOutcome(const ProcessRunner::Outcome &outcome);
    void pollPlayerSocket();
    void releasePlaybackSession();

    ProcessRunner *m_activeRunner = nullptr;
    QTimer m_socketPollTimer;
    QElapsedTimer m_playbackClock;
    QString m_socketPath;
    MpvIpcWatcher *m_watcher = nullptr;
    bool m_playerReady = false;
    quint64 m_captureSequence = 0;
};
