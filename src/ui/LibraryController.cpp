#include "ui/LibraryController.h"

#include "storage/LibraryStore.h"

#include <QDateTime>

#include <algorithm>

namespace
{
QVariantMap makeShow(const QString &title, const QString &query, int index)
{
    QVariantMap show;
    show.insert(QStringLiteral("title"), title);
    show.insert(QStringLiteral("query"), query);
    show.insert(QStringLiteral("index"), index);
    show.insert(QStringLiteral("alternativeTitles"), QVariantList());
    show.insert(QStringLiteral("anilistId"), 0);
    show.insert(QStringLiteral("coverUrl"), QString());
    show.insert(QStringLiteral("bannerUrl"), QString());
    show.insert(QStringLiteral("description"), QString());
    show.insert(QStringLiteral("episodesTotal"), 0);
    show.insert(QStringLiteral("score"), 0);
    show.insert(QStringLiteral("year"), 0);
    return show;
}

QVariantMap findEpisodeDetail(const QVariantList &details, const QString &episode)
{
    for (const QVariant &entry : details) {
        const QVariantMap detail = entry.toMap();
        if (detail.value(QStringLiteral("episode")).toString() == episode) {
            return detail;
        }
    }
    return QVariantMap();
}
}

LibraryController::LibraryController(QObject *parent)
    : QObject(parent)
{
    const LibrarySettings settings = LibraryStore::settings();
    m_mode = settings.mode;
    m_quality = settings.quality;
    m_subtitleDelay = settings.subtitleDelaySeconds;
    m_skipIntro = settings.skipIntro;
    m_discordPresence = settings.discordPresence;
    m_discord.setEnabled(m_discordPresence);
    m_continueWatching = LibraryStore::continueWatching();
    m_favorites = LibraryStore::favorites();
    m_history = LibraryStore::history();
    m_home.setLocalItems(m_continueWatching, m_favorites, m_history);

    connect(&m_backend, &AniCliBackend::searchCompleted, this, &LibraryController::handleSearchCompleted);
    connect(&m_backend, &AniCliBackend::episodesCompleted, this, &LibraryController::handleEpisodesCompleted);
    connect(&m_backend, &AniCliBackend::playbackStarted, this, &LibraryController::handlePlaybackStarted);
    connect(&m_backend, &AniCliBackend::playbackEnded, this, &LibraryController::handlePlaybackEnded);
    connect(&m_backend, &AniCliBackend::subtitleDelayChanged, this, &LibraryController::setSubtitleDelay);
    connect(&m_backend, &AniCliBackend::playbackStateChanged, this, &LibraryController::handlePlaybackStateChanged);
    connect(&m_backend, &AniCliBackend::failed, this, &LibraryController::handleBackendFailure);

    connect(&m_episodeMetadata, &EpisodeMetadata::detailsLoaded, this, &LibraryController::handleEpisodeDetailsLoaded);
    connect(&m_artwork, &ArtworkResolver::lookupStarted, this, &LibraryController::handleArtworkLookupStarted);
    connect(&m_artwork, &ArtworkResolver::lookupFinished, this, &LibraryController::handleArtworkLookupFinished);
    connect(&m_anilist, &AniListClient::suggestionsFetched, this, [this](const QString &text, bool newestFirst, const QVariantList &shows) {
        if (text == m_latestSuggestionText && newestFirst == m_latestSuggestionNewestFirst) {
            emit suggestionsReady(text, shows);
        }
    });
    connect(&m_anilist, &AniListClient::relatedSeriesFetched, this, &LibraryController::relatedSeriesLoaded);
    connect(&m_home, &HomeCatalog::rowsChanged, this, &LibraryController::homeRowsChanged);
    connect(&m_home, &HomeCatalog::rowChanged, this, [this](const QString &key) {
        emit homeRowChanged(key);
        if (key == trendingRowKey) {
            emit trendingChanged();
        } else if (key == popularSeasonRowKey) {
            emit popularChanged();
        }
    });
}

bool LibraryController::busy() const
{
    return m_busy;
}

QString LibraryController::busyMessage() const
{
    return m_busyMessage;
}

QVariantList LibraryController::trending() const
{
    return m_home.itemsFor(trendingRowKey);
}

QVariantList LibraryController::popular() const
{
    return m_home.itemsFor(popularSeasonRowKey);
}

QVariantList LibraryController::continueWatching() const
{
    return m_continueWatching;
}

QVariantList LibraryController::favorites() const
{
    return m_favorites;
}

QVariantList LibraryController::history() const
{
    return m_history;
}

QVariantList LibraryController::homeRows() const
{
    return m_home.rows();
}

QString LibraryController::mode() const
{
    return m_mode;
}

QString LibraryController::quality() const
{
    return m_quality;
}

bool LibraryController::skipIntro() const
{
    return m_skipIntro;
}

bool LibraryController::playing() const
{
    return m_playing;
}

void LibraryController::setMode(const QString &mode)
{
    const QString normalized = mode == QLatin1String("dub") ? QStringLiteral("dub") : QStringLiteral("sub");
    if (normalized == m_mode) {
        return;
    }
    m_mode = normalized;
    saveSettings();
    emit settingsChanged();
}

void LibraryController::setQuality(const QString &quality)
{
    if (!LibraryStore::qualityChoices().contains(quality) || quality == m_quality) {
        return;
    }
    m_quality = quality;
    saveSettings();
    emit settingsChanged();
}

double LibraryController::subtitleDelay() const
{
    return m_subtitleDelay;
}

bool LibraryController::discordPresence() const
{
    return m_discordPresence;
}

void LibraryController::setDiscordPresence(bool enabled)
{
    if (enabled == m_discordPresence) {
        return;
    }
    m_discordPresence = enabled;
    m_discord.setEnabled(enabled);
    saveSettings();
    emit settingsChanged();
}

void LibraryController::setSubtitleDelay(double seconds)
{
    const double clamped = LibraryStore::clampSubtitleDelay(seconds);
    if (qFuzzyCompare(1.0 + clamped, 1.0 + m_subtitleDelay)) {
        return;
    }
    m_subtitleDelay = clamped;
    saveSettings();
    emit settingsChanged();
}

void LibraryController::setSkipIntro(bool skipIntro)
{
    if (skipIntro == m_skipIntro) {
        return;
    }
    m_skipIntro = skipIntro;
    saveSettings();
    emit settingsChanged();
}

void LibraryController::search(const QString &query)
{
    const QString trimmedQuery = query.trimmed();
    if (m_playing || trimmedQuery.isEmpty()) {
        return;
    }
    abandonPendingOperation();
    m_pendingQuery = trimmedQuery;
    beginOperation(Operation::Searching, QStringLiteral("Searching for %1...").arg(trimmedQuery));
    m_backend.searchAnime(trimmedQuery, currentOptions());
}

void LibraryController::openShow(const QVariantMap &show)
{
    if (m_playing) {
        return;
    }
    abandonPendingOperation();
    m_pendingShow = show;
    const QString query = show.value(QStringLiteral("query")).toString();
    const int index = show.value(QStringLiteral("index")).toInt();
    if (index > 0) {
        beginOperation(Operation::LoadingEpisodes, QStringLiteral("Loading episodes..."));
        m_backend.listEpisodes(query, index, currentOptions());
        return;
    }
    beginOperation(Operation::Resolving, QStringLiteral("Finding a source..."));
    m_backend.searchAnime(query, currentOptions());
}

void LibraryController::play(const QVariantMap &show, const QString &episode)
{
    if (m_busy || episode.isEmpty()) {
        return;
    }
    m_pendingShow = show;
    const int index = std::max(1, show.value(QStringLiteral("index")).toInt());
    m_pendingShow.insert(QStringLiteral("index"), index);
    m_pendingEpisode = episode;

    AniCliOptions options = currentOptions();
    options.startSeconds = resumeSecondsFor(show.value(QStringLiteral("title")).toString(), episode);

    m_playing = true;
    emit playingChanged();
    beginOperation(Operation::Playing, QStringLiteral("Starting player..."));
    m_backend.playEpisode(show.value(QStringLiteral("query")).toString(), index, episode, options);
}

void LibraryController::cancel()
{
    m_backend.cancel();
    m_artwork.cancel();
    const bool wasPlaying = m_playing;
    m_playing = false;
    m_operation = Operation::Idle;
    setBusy(false);
    if (wasPlaying) {
        clearPresence();
        emit playingChanged();
    }
}

void LibraryController::abandonPendingOperation()
{
    if (m_busy && !m_playing) {
        m_backend.cancel();
        m_artwork.cancel();
        m_operation = Operation::Idle;
        setBusy(false);
    }
}

void LibraryController::toggleFavorite(const QVariantMap &show)
{
    const QString title = show.value(QStringLiteral("title")).toString();
    if (title.isEmpty()) {
        return;
    }
    if (isFavorite(title)) {
        m_favorites = LibraryStore::withoutTitle(m_favorites, title);
    } else {
        m_favorites.prepend(show);
    }
    LibraryStore::saveFavorites(m_favorites);
    emit favoritesChanged();
    m_home.setLocalItems(m_continueWatching, m_favorites, m_history);
}

bool LibraryController::isFavorite(const QString &title) const
{
    return std::any_of(m_favorites.cbegin(), m_favorites.cend(), [&title](const QVariant &entry) {
        return entry.toMap().value(QStringLiteral("title")).toString() == title;
    });
}

double LibraryController::episodeProgress(const QString &title, const QString &episode) const
{
    const QVariantMap continued = LibraryStore::findEpisodeEntry(m_continueWatching, title, episode);
    if (!continued.isEmpty()) {
        return continued.value(QStringLiteral("progress")).toDouble();
    }
    return LibraryStore::findEpisodeEntry(m_history, title, episode).value(QStringLiteral("progress")).toDouble();
}

void LibraryController::refreshHome()
{
    m_home.loadRow(trendingRowKey, true);
}

void LibraryController::loadHomeRow(const QString &key)
{
    m_home.loadRow(key, false);
}

void LibraryController::loadRelatedSeries(int anilistId)
{
    if (anilistId > 0) {
        m_anilist.fetchRelatedSeries(anilistId);
    }
}

void LibraryController::suggest(const QString &text, bool newestFirst)
{
    const QString trimmed = text.trimmed();
    m_latestSuggestionText = trimmed;
    m_latestSuggestionNewestFirst = newestFirst;
    if (trimmed.isEmpty()) {
        emit suggestionsReady(trimmed, m_home.itemsFor(trendingRowKey));
        return;
    }
    m_anilist.fetchSuggestions(trimmed, newestFirst);
}

QVariantMap LibraryController::homeRow(const QString &key) const
{
    return m_home.row(key);
}

void LibraryController::setBusy(bool busy, const QString &message)
{
    m_busy = busy;
    m_busyMessage = busy ? message : QString();
    emit busyChanged();
}

void LibraryController::beginOperation(Operation operation, const QString &message)
{
    m_operation = operation;
    setBusy(true, message);
}

AniCliOptions LibraryController::currentOptions() const
{
    AniCliOptions options;
    options.mode = m_mode;
    options.quality = m_quality;
    options.skipIntro = m_skipIntro;
    options.subtitleDelaySeconds = m_subtitleDelay;
    return options;
}

double LibraryController::resumeSecondsFor(const QString &title, const QString &episode) const
{
    return LibraryStore::findEpisodeEntry(m_continueWatching, title, episode).value(QStringLiteral("positionSeconds")).toDouble();
}

void LibraryController::saveSettings()
{
    LibrarySettings settings;
    settings.mode = m_mode;
    settings.quality = m_quality;
    settings.skipIntro = m_skipIntro;
    settings.subtitleDelaySeconds = m_subtitleDelay;
    settings.discordPresence = m_discordPresence;
    LibraryStore::saveSettings(settings);
}

void LibraryController::handleSearchCompleted(const QList<SearchEntry> &entries)
{
    if (m_operation == Operation::Resolving) {
        resolveShow(entries);
        return;
    }
    if (m_operation != Operation::Searching) {
        return;
    }
    QVariantList shows;
    for (const SearchEntry &entry : entries) {
        shows.append(makeShow(entry.title, m_pendingQuery, entry.index));
    }
    m_artwork.resolve(shows);
}

void LibraryController::resolveShow(const QList<SearchEntry> &entries)
{
    if (entries.isEmpty()) {
        m_operation = Operation::Idle;
        setBusy(false);
        emit backendFailed(AniCliError{QStringLiteral("noResults"), QStringLiteral("No results"), QStringLiteral("No source matched this title."), QString()}.toVariantMap());
        return;
    }

    QStringList candidates;
    candidates.append(m_pendingShow.value(QStringLiteral("title")).toString().toLower());
    candidates.append(m_pendingShow.value(QStringLiteral("query")).toString().toLower());
    for (const QString &alternative : m_pendingShow.value(QStringLiteral("alternativeTitles")).toStringList()) {
        candidates.append(alternative.toLower());
    }

    SearchEntry chosen = entries.first();
    for (const SearchEntry &entry : entries) {
        if (candidates.contains(entry.title.toLower())) {
            chosen = entry;
            break;
        }
    }

    m_pendingShow.insert(QStringLiteral("index"), chosen.index);
    m_pendingShow.insert(QStringLiteral("title"), chosen.title);
    emit showResolved(m_pendingShow);

    const QString query = m_pendingShow.value(QStringLiteral("query")).toString();
    beginOperation(Operation::LoadingEpisodes, QStringLiteral("Loading episodes..."));
    m_backend.listEpisodes(query, chosen.index, currentOptions());
}

void LibraryController::handleArtworkLookupStarted()
{
    m_operation = Operation::LoadingArtwork;
    setBusy(true, QStringLiteral("Loading artwork..."));
}

void LibraryController::handleArtworkLookupFinished(const QVariantList &shows)
{
    m_operation = Operation::Idle;
    setBusy(false);
    emit searchFinished(shows);
}

void LibraryController::handleEpisodesCompleted(const QStringList &episodes)
{
    if (m_operation != Operation::LoadingEpisodes) {
        return;
    }
    m_operation = Operation::Idle;
    setBusy(false);
    const QString title = m_pendingShow.value(QStringLiteral("title")).toString();
    emit episodesLoaded(title, episodes);
    m_episodeMetadata.load(title, m_pendingShow.value(QStringLiteral("anilistId")).toInt(), episodes);
}

void LibraryController::handlePlaybackStarted()
{
    if (m_operation != Operation::Playing) {
        return;
    }
    setBusy(true, QStringLiteral("Playing %1").arg(m_pendingEpisode));
    emit playbackStarted(m_pendingShow.value(QStringLiteral("title")).toString(), m_pendingEpisode);
    m_presenceActive = true;
    m_presencePositionSeconds = 0.0;
    m_presenceDurationSeconds = 0.0;
    m_presencePaused = false;
    updatePresence();
}

void LibraryController::handlePlaybackEnded(double positionSeconds, double durationSeconds)
{
    if (m_operation != Operation::Playing) {
        return;
    }
    const QString title = m_pendingShow.value(QStringLiteral("title")).toString();
    const QString episode = m_pendingEpisode;
    const double progress = durationSeconds > 0.0 ? std::clamp(positionSeconds / durationSeconds, 0.0, 1.0) : 0.0;
    recordPlayback(positionSeconds, progress);

    clearPresence();
    m_operation = Operation::Idle;
    m_playing = false;
    setBusy(false);
    emit playingChanged();
    emit playbackFinished(title, episode);
}

void LibraryController::handleBackendFailure(const AniCliError &error)
{
    const bool wasPlaying = m_playing;
    m_operation = Operation::Idle;
    m_playing = false;
    setBusy(false);
    if (wasPlaying) {
        clearPresence();
        emit playingChanged();
    }
    emit backendFailed(error.toVariantMap());
}

void LibraryController::recordPlayback(double positionSeconds, double progress)
{
    QVariantMap entry = m_pendingShow;
    entry.insert(QStringLiteral("episode"), m_pendingEpisode);
    entry.insert(QStringLiteral("progress"), progress);
    entry.insert(QStringLiteral("positionSeconds"), positionSeconds);
    entry.insert(QStringLiteral("watchedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    m_history = LibraryStore::recordHistory(m_history, entry);
    LibraryStore::saveHistory(m_history);
    emit historyChanged();

    m_continueWatching = LibraryStore::recordContinueWatching(m_continueWatching, entry, progress);
    LibraryStore::saveContinueWatching(m_continueWatching);
    emit continueWatchingChanged();
    m_home.setLocalItems(m_continueWatching, m_favorites, m_history);
}

void LibraryController::handlePlaybackStateChanged(double positionSeconds, double durationSeconds, bool paused)
{
    m_presencePositionSeconds = positionSeconds;
    m_presenceDurationSeconds = durationSeconds;
    m_presencePaused = paused;
    updatePresence();
}

void LibraryController::handleEpisodeDetailsLoaded(const QString &title, const QVariantList &details)
{
    m_detailsTitle = title;
    m_episodeDetails = details;
    emit episodeDetailsLoaded(title, details);
    updatePresence();
}

void LibraryController::updatePresence()
{
    if (!m_presenceActive) {
        return;
    }
    const QString title = m_pendingShow.value(QStringLiteral("title")).toString();
    const QVariantMap detail = m_detailsTitle == title ? findEpisodeDetail(m_episodeDetails, m_pendingEpisode) : QVariantMap();
    const QString thumbnailUrl = detail.value(QStringLiteral("thumbnailUrl")).toString();
    m_discord.showPlayback(
        title,
        m_pendingEpisode,
        detail.value(QStringLiteral("title")).toString(),
        thumbnailUrl.isEmpty() ? m_pendingShow.value(QStringLiteral("coverUrl")).toString() : thumbnailUrl,
        m_presencePositionSeconds,
        m_presenceDurationSeconds,
        m_presencePaused);
}

void LibraryController::clearPresence()
{
    m_presenceActive = false;
    m_discord.clear();
}
