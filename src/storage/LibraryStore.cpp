#include "storage/LibraryStore.h"

#include "storage/Storage.h"

#include <QJsonArray>
#include <QJsonObject>

#include <algorithm>
#include <cmath>

namespace
{
const QString favoritesFileName = QStringLiteral("favorites.json");
const QString historyFileName = QStringLiteral("history.json");
const QString continueWatchingFileName = QStringLiteral("continue_watching.json");
const QString settingsFileName = QStringLiteral("settings.json");
const QStringList qualityChoicesList{QStringLiteral("best"), QStringLiteral("1080p"), QStringLiteral("720p"), QStringLiteral("480p"), QStringLiteral("worst")};
constexpr int MaximumHistoryEntries = 200;
constexpr int MaximumContinueWatchingEntries = 30;
constexpr double CompletionThreshold = 0.9;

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
}

QVariantList LibraryStore::favorites()
{
    return loadEntries(favoritesFileName);
}

QVariantList LibraryStore::history()
{
    return loadEntries(historyFileName);
}

QVariantList LibraryStore::continueWatching()
{
    return loadEntries(continueWatchingFileName);
}

void LibraryStore::saveFavorites(const QVariantList &entries)
{
    saveEntries(favoritesFileName, entries);
}

void LibraryStore::saveHistory(const QVariantList &entries)
{
    saveEntries(historyFileName, entries);
}

void LibraryStore::saveContinueWatching(const QVariantList &entries)
{
    saveEntries(continueWatchingFileName, entries);
}

LibrarySettings LibraryStore::settings()
{
    const QJsonObject values = Storage::load(Storage::configFilePath(settingsFileName)).toObject();
    LibrarySettings loaded;
    if (values.value(QStringLiteral("mode")).toString() == QLatin1String("dub")) {
        loaded.mode = QStringLiteral("dub");
    }
    const QString quality = values.value(QStringLiteral("quality")).toString();
    if (qualityChoicesList.contains(quality)) {
        loaded.quality = quality;
    }
    loaded.skipIntro = values.value(QStringLiteral("skipIntro")).toBool(false);
    loaded.subtitleDelaySeconds = clampSubtitleDelay(values.value(QStringLiteral("subtitleDelaySeconds")).toDouble(0.0));
    loaded.discordPresence = values.value(QStringLiteral("discordPresence")).toBool(true);
    return loaded;
}

void LibraryStore::saveSettings(const LibrarySettings &current)
{
    QJsonObject values;
    values.insert(QStringLiteral("mode"), current.mode);
    values.insert(QStringLiteral("quality"), current.quality);
    values.insert(QStringLiteral("skipIntro"), current.skipIntro);
    values.insert(QStringLiteral("subtitleDelaySeconds"), current.subtitleDelaySeconds);
    values.insert(QStringLiteral("discordPresence"), current.discordPresence);
    Storage::save(Storage::configFilePath(settingsFileName), values);
}

double LibraryStore::clampSubtitleDelay(double seconds)
{
    constexpr double limitSeconds = 10.0;
    if (!std::isfinite(seconds)) {
        return 0.0;
    }
    return std::round(std::clamp(seconds, -limitSeconds, limitSeconds) * 100.0) / 100.0;
}

const QStringList &LibraryStore::qualityChoices()
{
    return qualityChoicesList;
}

QVariantMap LibraryStore::findEpisodeEntry(const QVariantList &entries, const QString &title, const QString &episode)
{
    for (const QVariant &entry : entries) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("title")).toString() == title && map.value(QStringLiteral("episode")).toString() == episode) {
            return map;
        }
    }
    return QVariantMap();
}

QVariantList LibraryStore::withoutTitle(const QVariantList &entries, const QString &title)
{
    return keepMatching(entries, [&title](const QVariantMap &entry) {
        return entry.value(QStringLiteral("title")).toString() != title;
    });
}

QVariantList LibraryStore::recordHistory(const QVariantList &history, const QVariantMap &entry)
{
    const QString title = entry.value(QStringLiteral("title")).toString();
    const QString episode = entry.value(QStringLiteral("episode")).toString();
    QVariantList updated = keepMatching(history, [&title, &episode](const QVariantMap &existing) {
        return existing.value(QStringLiteral("title")).toString() != title
            || existing.value(QStringLiteral("episode")).toString() != episode;
    });
    updated.prepend(entry);
    if (updated.size() > MaximumHistoryEntries) {
        updated.resize(MaximumHistoryEntries);
    }
    return updated;
}

QVariantList LibraryStore::recordContinueWatching(const QVariantList &continued, const QVariantMap &entry, double progress)
{
    QVariantList updated = withoutTitle(continued, entry.value(QStringLiteral("title")).toString());
    if (progress < CompletionThreshold) {
        updated.prepend(entry);
    }
    if (updated.size() > MaximumContinueWatchingEntries) {
        updated.resize(MaximumContinueWatchingEntries);
    }
    return updated;
}
