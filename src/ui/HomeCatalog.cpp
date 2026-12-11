#include "ui/HomeCatalog.h"

#include "metadata/AniListQueries.h"

#include <QStringList>
#include <QVariantMap>

#include <utility>

namespace
{
const QString continueWatchingKey = QStringLiteral("continueWatching");
const QString favoritesKey = QStringLiteral("favorites");
const QString historyKey = QStringLiteral("history");
const QString genreKeyPrefix = QStringLiteral("genre:");

HomeRow localRow(const QString &key, const QString &title, const QString &kind = QStringLiteral("poster"))
{
    HomeRow row;
    row.key = key;
    row.title = title;
    row.kind = kind;
    row.remote = false;
    row.loaded = true;
    return row;
}

HomeRow remoteRow(const QString &key, const QString &title)
{
    HomeRow row;
    row.key = key;
    row.title = title;
    return row;
}
}

HomeCatalog::HomeCatalog(AniListClient &anilist, QObject *parent)
    : QObject(parent)
    , m_anilist(anilist)
{
    m_rows.append(localRow(continueWatchingKey, QStringLiteral("Continue watching"), QStringLiteral("progress")));
    m_rows.append(localRow(favoritesKey, QStringLiteral("Favorites")));
    m_rows.append(remoteRow(trendingRowKey, QStringLiteral("Trending")));
    m_rows.append(remoteRow(popularSeasonRowKey, QStringLiteral("Popular this season")));
    m_rows.append(remoteRow(QStringLiteral("airingNow"), QStringLiteral("Airing now")));
    m_rows.append(remoteRow(QStringLiteral("topRated"), QStringLiteral("Top rated")));
    m_rows.append(remoteRow(QStringLiteral("upcoming"), QStringLiteral("Upcoming")));
    const QStringList genres{QStringLiteral("Action"), QStringLiteral("Romance"), QStringLiteral("Comedy"),
                             QStringLiteral("Fantasy"), QStringLiteral("Slice of Life"), QStringLiteral("Sci-Fi")};
    for (const QString &genre : genres) {
        m_rows.append(remoteRow(genreKeyPrefix + genre, genre));
    }
    m_rows.append(localRow(historyKey, QStringLiteral("History")));

    connect(&m_anilist, &AniListClient::pageFetched, this, &HomeCatalog::handlePageFetched);
}

QVariantList HomeCatalog::rows() const
{
    QVariantList result;
    result.reserve(m_rows.size());
    for (const HomeRow &row : m_rows) {
        QVariantMap entry;
        entry.insert(QStringLiteral("key"), row.key);
        entry.insert(QStringLiteral("title"), row.title);
        entry.insert(QStringLiteral("kind"), row.kind);
        entry.insert(QStringLiteral("items"), row.items);
        entry.insert(QStringLiteral("loading"), row.loading);
        entry.insert(QStringLiteral("loaded"), row.loaded);
        result.append(entry);
    }
    return result;
}

QVariantList HomeCatalog::itemsFor(const QString &key) const
{
    const HomeRow *row = findRow(key);
    return row ? row->items : QVariantList();
}

void HomeCatalog::setLocalItems(const QVariantList &continueWatching, const QVariantList &favorites, const QVariantList &history)
{
    const std::pair<QString, const QVariantList *> locals[] = {
        {continueWatchingKey, &continueWatching}, {favoritesKey, &favorites}, {historyKey, &history}};
    for (const auto &[key, items] : locals) {
        if (HomeRow *row = findRow(key)) {
            row->items = *items;
        }
    }
    emit rowsChanged();
}

void HomeCatalog::loadRow(const QString &key, bool force)
{
    HomeRow *row = findRow(key);
    if (!row || !row->remote || row->loading || (row->loaded && !force)) {
        return;
    }
    row->loading = true;
    row->loaded = false;
    emit rowsChanged();
    m_anilist.fetchPage(key, AniListQueries::homeRowArguments(key));
}

void HomeCatalog::handlePageFetched(const QString &key, const QVariantList &shows)
{
    HomeRow *row = findRow(key);
    if (!row || !row->remote) {
        return;
    }
    row->items = shows;
    row->loading = false;
    row->loaded = true;
    emit rowsChanged();
}

HomeRow *HomeCatalog::findRow(const QString &key)
{
    for (HomeRow &row : m_rows) {
        if (row.key == key) {
            return &row;
        }
    }
    return nullptr;
}

const HomeRow *HomeCatalog::findRow(const QString &key) const
{
    for (const HomeRow &row : m_rows) {
        if (row.key == key) {
            return &row;
        }
    }
    return nullptr;
}
