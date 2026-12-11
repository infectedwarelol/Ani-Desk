#include "LibraryController.h"

#include "Storage.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>

namespace
{
const QString favoritesFileName = QStringLiteral("favorites.json");
const QString historyFileName = QStringLiteral("history.json");
const QString continueWatchingFileName = QStringLiteral("continue_watching.json");
const QString settingsFileName = QStringLiteral("settings.json");
const QStringList qualityChoices{QStringLiteral("best"), QStringLiteral("1080p"), QStringLiteral("720p"), QStringLiteral("480p"), QStringLiteral("worst")};
const QStringList artworkKeys{
    QStringLiteral("alternativeTitles"),
    QStringLiteral("anilistId"),
    QStringLiteral("coverUrl"),
    QStringLiteral("bannerUrl"),
    QStringLiteral("description"),
    QStringLiteral("episodesTotal"),
    QStringLiteral("score"),
    QStringLiteral("year"),
};
constexpr int MaximumHistoryEntries = 200;
constexpr int MaximumContinueWatchingEntries = 30;
constexpr double CompletionThreshold = 0.9;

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

QVariantList loadEntries(const QString &fileName)
{
    return Storage::load(Storage::dataFilePath(fileName)).toArray().toVariantList();
}

void saveEntries(const QString &fileName, const QVariantList &entries)
{
    Storage::save(Storage::dataFilePath(fileName), QJsonArray::fromVariantList(entries));
}

template <typename Predicate>
QVariantList keepMatching(const QVariantList &entries, Predicate keep)
{
    QVariantList kept;
    kept.reserve(entries.size());
    for (const QVariant &entry : entries) {
        if (keep(entry.toMap())) {
            kept.append(entry);
        }
    }
    return kept;
}

QVariantMap findEpisodeEntry(const QVariantList &entries, const QString &title, const QString &episode)
{
    for (const QVariant &entry : entries) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("title")).toString() == title && map.value(QStringLiteral("episode")).toString() == episode) {
            return map;
        }
    }
    return QVariantMap();
}
}

LibraryController::LibraryController(QObject *parent)
    : QObject(parent)
    , m_mode(QStringLiteral("sub"))
    , m_quality(QStringLiteral("best"))
{
    loadSettings();
    m_continueWatching = loadEntries(continueWatchingFileName);
    m_favorites = loadEntries(favoritesFileName);
    m_history = loadEntries(historyFileName);

    connect(&m_backend, &AniCliBackend::searchCompleted, this, &LibraryController::handleSearchCompleted);
    connect(&m_backend, &AniCliBackend::episodesCompleted, this, &LibraryController::handleEpisodesCompleted);
    connect(&m_backend, &AniCliBackend::playbackStarted, this, &LibraryController::handlePlaybackStarted);
    connect(&m_backend, &AniCliBackend::playbackEnded, this, &LibraryController::handlePlaybackEnded);
    connect(&m_backend, &AniCliBackend::failed, this, &LibraryController::handleBackendFailure);

    connect(&m_anilist, &AniListClient::mediaFound, this, &LibraryController::handleMediaFound);
    connect(&m_anilist, &AniListClient::trendingFetched, this, [this](const QVariantList &shows) {
        m_trending = shows;
        emit trendingChanged();
    });
    connect(&m_anilist, &AniListClient::popularFetched, this, [this](const QVariantList &shows) {
        m_popular = shows;
        emit popularChanged();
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
    return m_trending;
}

QVariantList LibraryController::popular() const
{
    return m_popular;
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
    if (!qualityChoices.contains(quality) || quality == m_quality) {
        return;
    }
    m_quality = quality;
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
    if (m_busy || trimmedQuery.isEmpty()) {
        return;
    }
    m_pendingQuery = trimmedQuery;
    beginOperation(Operation::Searching, QStringLiteral("Searching for %1...").arg(trimmedQuery));
    m_backend.searchAnime(trimmedQuery, currentOptions());
}

void LibraryController::openShow(const QVariantMap &show)
{
    if (m_busy) {
        return;
    }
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
    m_pendingArtworkShows.clear();
    m_awaitingArtwork.clear();
    const bool wasPlaying = m_playing;
    m_playing = false;
    m_operation = Operation::Idle;
    setBusy(false);
    if (wasPlaying) {
        emit playingChanged();
    }
}

void LibraryController::toggleFavorite(const QVariantMap &show)
{
    const QString title = show.value(QStringLiteral("title")).toString();
    if (title.isEmpty()) {
        return;
    }
    if (isFavorite(title)) {
        m_favorites = keepMatching(m_favorites, [&title](const QVariantMap &entry) {
            return entry.value(QStringLiteral("title")).toString() != title;
        });
    } else {
        m_favorites.prepend(show);
    }
    persistFavorites();
    emit favoritesChanged();
}

bool LibraryController::isFavorite(const QString &title) const
{
    return std::any_of(m_favorites.cbegin(), m_favorites.cend(), [&title](const QVariant &entry) {
        return entry.toMap().value(QStringLiteral("title")).toString() == title;
    });
}

double LibraryController::episodeProgress(const QString &title, const QString &episode) const
{
    const QVariantMap continued = findEpisodeEntry(m_continueWatching, title, episode);
    if (!continued.isEmpty()) {
        return continued.value(QStringLiteral("progress")).toDouble();
    }
    return findEpisodeEntry(m_history, title, episode).value(QStringLiteral("progress")).toDouble();
}

void LibraryController::refreshHome()
{
    m_anilist.fetchTrending();
    m_anilist.fetchPopular();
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
    return options;
}

double LibraryController::resumeSecondsFor(const QString &title, const QString &episode) const
{
    return findEpisodeEntry(m_continueWatching, title, episode).value(QStringLiteral("positionSeconds")).toDouble();
}

void LibraryController::saveSettings()
{
    QJsonObject settings;
    settings.insert(QStringLiteral("mode"), m_mode);
    settings.insert(QStringLiteral("quality"), m_quality);
    settings.insert(QStringLiteral("skipIntro"), m_skipIntro);
    Storage::save(Storage::configFilePath(settingsFileName), settings);
}

void LibraryController::loadSettings()
{
    const QJsonObject settings = Storage::load(Storage::configFilePath(settingsFileName)).toObject();
    if (settings.value(QStringLiteral("mode")).toString() == QLatin1String("dub")) {
        m_mode = QStringLiteral("dub");
    }
    const QString quality = settings.value(QStringLiteral("quality")).toString();
    if (qualityChoices.contains(quality)) {
        m_quality = quality;
    }
    m_skipIntro = settings.value(QStringLiteral("skipIntro")).toBool(false);
}

void LibraryController::persistFavorites()
{
    saveEntries(favoritesFileName, m_favorites);
}

void LibraryController::persistHistory()
{
    saveEntries(historyFileName, m_history);
}

void LibraryController::persistContinueWatching()
{
    saveEntries(continueWatchingFileName, m_continueWatching);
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
    beginArtworkLookup(shows);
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

void LibraryController::beginArtworkLookup(const QVariantList &shows)
{
    m_pendingArtworkShows = shows;
    m_awaitingArtwork.clear();
    for (const QVariant &entry : shows) {
        const QString title = entry.toMap().value(QStringLiteral("title")).toString();
        if (!m_artworkByTitle.contains(title)) {
            m_awaitingArtwork.insert(title);
        }
    }

    if (m_awaitingArtwork.isEmpty()) {
        finishArtworkLookup();
        return;
    }

    m_operation = Operation::LoadingArtwork;
    setBusy(true, QStringLiteral("Loading artwork..."));
    const QSet<QString> titles = m_awaitingArtwork;
    for (const QString &title : titles) {
        m_anilist.searchMedia(title);
    }
}

void LibraryController::handleMediaFound(const QString &title, const QVariantMap &media)
{
    m_artworkByTitle.insert(title, media);
    if (m_operation != Operation::LoadingArtwork) {
        return;
    }
    m_awaitingArtwork.remove(title);
    if (m_awaitingArtwork.isEmpty()) {
        finishArtworkLookup();
    }
}

void LibraryController::finishArtworkLookup()
{
    QVariantList shows;
    for (const QVariant &entry : m_pendingArtworkShows) {
        QVariantMap show = entry.toMap();
        const QVariantMap media = m_artworkByTitle.value(show.value(QStringLiteral("title")).toString());
        for (const QString &key : artworkKeys) {
            if (media.contains(key)) {
                show.insert(key, media.value(key));
            }
        }
        shows.append(show);
    }
    m_pendingArtworkShows.clear();
    m_awaitingArtwork.clear();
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
    emit episodesLoaded(m_pendingShow.value(QStringLiteral("title")).toString(), episodes);
}

void LibraryController::handlePlaybackStarted()
{
    if (m_operation != Operation::Playing) {
        return;
    }
    setBusy(true, QStringLiteral("Playing %1").arg(m_pendingEpisode));
    emit playbackStarted(m_pendingShow.value(QStringLiteral("title")).toString(), m_pendingEpisode);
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
        emit playingChanged();
    }
    emit backendFailed(error.toVariantMap());
}

void LibraryController::recordPlayback(double positionSeconds, double progress)
{
    const QString title = m_pendingShow.value(QStringLiteral("title")).toString();
    const QString episode = m_pendingEpisode;

    QVariantMap entry = m_pendingShow;
    entry.insert(QStringLiteral("episode"), episode);
    entry.insert(QStringLiteral("progress"), progress);
    entry.insert(QStringLiteral("positionSeconds"), positionSeconds);
    entry.insert(QStringLiteral("watchedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    QVariantList history = keepMatching(m_history, [&title, &episode](const QVariantMap &existing) {
        return existing.value(QStringLiteral("title")).toString() != title
            || existing.value(QStringLiteral("episode")).toString() != episode;
    });
    history.prepend(entry);
    if (history.size() > MaximumHistoryEntries) {
        history.resize(MaximumHistoryEntries);
    }
    m_history = history;
    persistHistory();
    emit historyChanged();

    QVariantList continued = keepMatching(m_continueWatching, [&title](const QVariantMap &existing) {
        return existing.value(QStringLiteral("title")).toString() != title;
    });
    if (progress < CompletionThreshold) {
        continued.prepend(entry);
    }
    if (continued.size() > MaximumContinueWatchingEntries) {
        continued.resize(MaximumContinueWatchingEntries);
    }
    m_continueWatching = continued;
    persistContinueWatching();
    emit continueWatchingChanged();
}
