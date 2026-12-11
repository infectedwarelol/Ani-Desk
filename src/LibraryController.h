#pragma once

#include "AniCliBackend.h"
#include "AniListClient.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class LibraryController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyMessage READ busyMessage NOTIFY busyChanged)
    Q_PROPERTY(QVariantList trending READ trending NOTIFY trendingChanged)
    Q_PROPERTY(QVariantList popular READ popular NOTIFY popularChanged)
    Q_PROPERTY(QVariantList continueWatching READ continueWatching NOTIFY continueWatchingChanged)
    Q_PROPERTY(QVariantList favorites READ favorites NOTIFY favoritesChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY settingsChanged)
    Q_PROPERTY(QString quality READ quality WRITE setQuality NOTIFY settingsChanged)
    Q_PROPERTY(bool skipIntro READ skipIntro WRITE setSkipIntro NOTIFY settingsChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)

public:
    explicit LibraryController(QObject *parent = nullptr);

    bool busy() const;
    QString busyMessage() const;
    QVariantList trending() const;
    QVariantList popular() const;
    QVariantList continueWatching() const;
    QVariantList favorites() const;
    QVariantList history() const;
    QString mode() const;
    QString quality() const;
    bool skipIntro() const;
    bool playing() const;

    void setMode(const QString &mode);
    void setQuality(const QString &quality);
    void setSkipIntro(bool skipIntro);

    Q_INVOKABLE void search(const QString &query);
    Q_INVOKABLE void openShow(const QVariantMap &show);
    Q_INVOKABLE void play(const QVariantMap &show, const QString &episode);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void toggleFavorite(const QVariantMap &show);
    Q_INVOKABLE bool isFavorite(const QString &title) const;
    Q_INVOKABLE double episodeProgress(const QString &title, const QString &episode) const;
    Q_INVOKABLE void refreshHome();

signals:
    void busyChanged();
    void trendingChanged();
    void popularChanged();
    void continueWatchingChanged();
    void favoritesChanged();
    void historyChanged();
    void settingsChanged();
    void playingChanged();

    void searchFinished(const QVariantList &shows);
    void backendFailed(const QVariantMap &error);
    void showResolved(const QVariantMap &show);
    void episodesLoaded(const QString &title, const QStringList &episodes);
    void playbackStarted(const QString &title, const QString &episode);
    void playbackFinished(const QString &title, const QString &episode);

private:
    enum class Operation { Idle, Searching, Resolving, LoadingEpisodes, LoadingArtwork, Playing };

    void setBusy(bool busy, const QString &message = QString());
    void beginOperation(Operation operation, const QString &message);
    AniCliOptions currentOptions() const;
    double resumeSecondsFor(const QString &title, const QString &episode) const;
    void saveSettings();
    void loadSettings();
    void persistFavorites();
    void persistHistory();
    void persistContinueWatching();
    void handleSearchCompleted(const QList<SearchEntry> &entries);
    void resolveShow(const QList<SearchEntry> &entries);
    void beginArtworkLookup(const QVariantList &shows);
    void handleMediaFound(const QString &title, const QVariantMap &media);
    void finishArtworkLookup();
    void handleEpisodesCompleted(const QStringList &episodes);
    void handlePlaybackStarted();
    void handlePlaybackEnded(double positionSeconds, double durationSeconds);
    void handleBackendFailure(const AniCliError &error);
    void recordPlayback(double positionSeconds, double progress);

    AniCliBackend m_backend;
    AniListClient m_anilist;

    QVariantList m_trending;
    QVariantList m_popular;
    QVariantList m_continueWatching;
    QVariantList m_favorites;
    QVariantList m_history;

    QString m_mode;
    QString m_quality;
    bool m_skipIntro = false;

    bool m_busy = false;
    QString m_busyMessage;
    bool m_playing = false;
    Operation m_operation = Operation::Idle;

    QString m_pendingQuery;
    QVariantMap m_pendingShow;
    QString m_pendingEpisode;
    QVariantList m_pendingArtworkShows;
    QSet<QString> m_awaitingArtwork;
    QHash<QString, QVariantMap> m_artworkByTitle;
};
