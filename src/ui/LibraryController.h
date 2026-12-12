#pragma once

#include "backend/AniCliBackend.h"
#include "metadata/AniListClient.h"
#include "metadata/ArtworkResolver.h"
#include "metadata/EpisodeMetadata.h"
#include "discord/DiscordPresence.h"
#include "ui/HomeCatalog.h"

#include <QList>
#include <QObject>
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
    Q_PROPERTY(QVariantList homeRows READ homeRows NOTIFY homeRowsChanged)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY settingsChanged)
    Q_PROPERTY(QString quality READ quality WRITE setQuality NOTIFY settingsChanged)
    Q_PROPERTY(bool skipIntro READ skipIntro WRITE setSkipIntro NOTIFY settingsChanged)
    Q_PROPERTY(double subtitleDelay READ subtitleDelay WRITE setSubtitleDelay NOTIFY settingsChanged)
    Q_PROPERTY(bool discordPresence READ discordPresence WRITE setDiscordPresence NOTIFY settingsChanged)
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
    QVariantList homeRows() const;
    QString mode() const;
    QString quality() const;
    bool skipIntro() const;
    double subtitleDelay() const;
    bool discordPresence() const;
    bool playing() const;

    void setMode(const QString &mode);
    void setQuality(const QString &quality);
    void setSkipIntro(bool skipIntro);
    void setSubtitleDelay(double seconds);
    void setDiscordPresence(bool enabled);

    Q_INVOKABLE void search(const QString &query);
    Q_INVOKABLE void openShow(const QVariantMap &show);
    Q_INVOKABLE void play(const QVariantMap &show, const QString &episode);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void toggleFavorite(const QVariantMap &show);
    Q_INVOKABLE bool isFavorite(const QString &title) const;
    Q_INVOKABLE double episodeProgress(const QString &title, const QString &episode) const;
    Q_INVOKABLE void refreshHome();
    Q_INVOKABLE void loadHomeRow(const QString &key);
    Q_INVOKABLE void suggest(const QString &text, bool newestFirst = false);
    Q_INVOKABLE QVariantMap homeRow(const QString &key) const;
    Q_INVOKABLE void loadRelatedSeries(int anilistId);

signals:
    void busyChanged();
    void trendingChanged();
    void popularChanged();
    void continueWatchingChanged();
    void favoritesChanged();
    void historyChanged();
    void homeRowsChanged();
    void homeRowChanged(const QString &key);
    void settingsChanged();
    void playingChanged();

    void searchFinished(const QVariantList &shows);
    void backendFailed(const QVariantMap &error);
    void showResolved(const QVariantMap &show);
    void relatedSeriesLoaded(int anilistId, const QVariantList &shows);
    void episodesLoaded(const QString &title, const QStringList &episodes);
    void episodeDetailsLoaded(const QString &title, const QVariantList &details);
    void suggestionsReady(const QString &text, const QVariantList &shows);
    void playbackStarted(const QString &title, const QString &episode);
    void playbackFinished(const QString &title, const QString &episode);

private:
    enum class Operation { Idle, Searching, Resolving, LoadingEpisodes, LoadingArtwork, Playing };

    void setBusy(bool busy, const QString &message = QString());
    void abandonPendingOperation();
    void beginOperation(Operation operation, const QString &message);
    AniCliOptions currentOptions() const;
    double resumeSecondsFor(const QString &title, const QString &episode) const;
    void saveSettings();
    void handleSearchCompleted(const QList<SearchEntry> &entries);
    void resolveShow(const QList<SearchEntry> &entries);
    void handleArtworkLookupStarted();
    void handleArtworkLookupFinished(const QVariantList &shows);
    void handleEpisodesCompleted(const QStringList &episodes);
    void handlePlaybackStarted();
    void handlePlaybackEnded(double positionSeconds, double durationSeconds);
    void handlePlaybackStateChanged(double positionSeconds, double durationSeconds, bool paused);
    void handleEpisodeDetailsLoaded(const QString &title, const QVariantList &details);
    void handleBackendFailure(const AniCliError &error);
    void recordPlayback(double positionSeconds, double progress);
    void updatePresence();
    void clearPresence();

    AniCliBackend m_backend;
    AniListClient m_anilist;
    ArtworkResolver m_artwork{m_anilist};
    HomeCatalog m_home{m_anilist};
    EpisodeMetadata m_episodeMetadata{m_anilist};
    DiscordPresence m_discord;

    QVariantList m_continueWatching;
    QVariantList m_favorites;
    QVariantList m_history;

    QString m_mode;
    QString m_quality;
    bool m_skipIntro = false;
    double m_subtitleDelay = 0.0;
    bool m_discordPresence = true;

    bool m_busy = false;
    QString m_busyMessage;
    bool m_playing = false;
    Operation m_operation = Operation::Idle;

    QString m_pendingQuery;
    QString m_latestSuggestionText;
    bool m_latestSuggestionNewestFirst = false;
    QVariantMap m_pendingShow;
    QString m_pendingEpisode;

    QString m_detailsTitle;
    QVariantList m_episodeDetails;
    bool m_presenceActive = false;
    double m_presencePositionSeconds = 0.0;
    double m_presenceDurationSeconds = 0.0;
    bool m_presencePaused = false;
};
