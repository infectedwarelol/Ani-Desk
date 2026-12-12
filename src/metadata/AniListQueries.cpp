#include "metadata/AniListQueries.h"

#include <QDate>
#include <QJsonArray>
#include <QList>
#include <QSet>
#include <QStringList>

#include <algorithm>

namespace
{
constexpr int PageSize = 20;
const QString mediaFields = QStringLiteral("id idMal title { romaji english } description coverImage { extraLarge } bannerImage episodes averageScore seasonYear genres format");
const QString genreKeyPrefix = QStringLiteral("genre:");
const QString winter = QStringLiteral("WINTER");
const QString spring = QStringLiteral("SPRING");
const QString summer = QStringLiteral("SUMMER");
const QString fall = QStringLiteral("FALL");

struct SeasonSpan
{
    QString name;
    int year;
};

SeasonSpan seasonOf(const QDate &date)
{
    const int month = date.month();
    const int year = date.year();
    if (month == 12) {
        return {winter, year + 1};
    }
    if (month <= 2) {
        return {winter, year};
    }
    if (month <= 5) {
        return {spring, year};
    }
    if (month <= 8) {
        return {summer, year};
    }
    return {fall, year};
}

SeasonSpan nextSeasonOf(const SeasonSpan &season)
{
    if (season.name == winter) {
        return {spring, season.year};
    }
    if (season.name == spring) {
        return {summer, season.year};
    }
    if (season.name == summer) {
        return {fall, season.year};
    }
    return {winter, season.year + 1};
}

QString seasonArguments(const SeasonSpan &season)
{
    return QStringLiteral("season: %1, seasonYear: %2").arg(season.name).arg(season.year);
}
}

namespace AniListQueries
{
QString mediaSearch()
{
    return QStringLiteral("query ($search: String) { Media(search: $search, type: ANIME) { %1 } }").arg(mediaFields);
}

QString pageQuery(const QString &mediaArguments)
{
    return QStringLiteral("query { Page(perPage: %1) { media(%2, type: ANIME, isAdult: false) { %3 } } }")
        .arg(QString::number(PageSize), mediaArguments, mediaFields);
}

QString suggestionSearch(bool newestFirst)
{
    const QString sort = newestFirst ? QStringLiteral("[START_DATE_DESC, SEARCH_MATCH]") : QStringLiteral("SEARCH_MATCH");
    return QStringLiteral("query ($search: String) { Page(perPage: %1) { media(search: $search, type: ANIME, isAdult: false, sort: %2) { %3 } } }")
        .arg(QString::number(PageSize), sort, mediaFields);
}

QString relatedSeriesQuery()
{
    const QString relationFields = QStringLiteral("relationType node { type isAdult %1 relations { edges { relationType node { type isAdult %1 } } } }").arg(mediaFields);
    return QStringLiteral("query ($id: Int) { Media(id: $id) { id relations { edges { %1 } } } }").arg(relationFields);
}

QString latestEpisodesQuery()
{
    return QStringLiteral("query ($now: Int) { Page(perPage: 50) { airingSchedules(airingAt_lesser: $now, sort: TIME_DESC) { episode media { isAdult %1 } } } }")
        .arg(mediaFields);
}

QString streamingEpisodesQuery()
{
    return QStringLiteral("query($id:Int){ Media(id:$id){ streamingEpisodes { title thumbnail } } }");
}

QString trendingArguments()
{
    return QStringLiteral("sort: TRENDING_DESC");
}

QString popularSeasonArguments()
{
    return QStringLiteral("sort: POPULARITY_DESC, ") + seasonArguments(seasonOf(QDate::currentDate()));
}

QString airingNowArguments()
{
    return QStringLiteral("status: RELEASING, sort: POPULARITY_DESC");
}

QString topRatedArguments()
{
    return QStringLiteral("sort: SCORE_DESC");
}

QString upcomingArguments()
{
    return QStringLiteral("sort: POPULARITY_DESC, ") + seasonArguments(nextSeasonOf(seasonOf(QDate::currentDate())));
}

QString genreArguments(const QString &genre)
{
    return QStringLiteral("genre: \"%1\", sort: POPULARITY_DESC").arg(genre);
}

QString homeRowArguments(const QString &key)
{
    if (key == QLatin1String("trending")) {
        return trendingArguments();
    }
    if (key == QLatin1String("popularSeason")) {
        return popularSeasonArguments();
    }
    if (key == QLatin1String("airingNow")) {
        return airingNowArguments();
    }
    if (key == QLatin1String("topRated")) {
        return topRatedArguments();
    }
    if (key == QLatin1String("upcoming")) {
        return upcomingArguments();
    }
    if (key.startsWith(genreKeyPrefix)) {
        return genreArguments(key.mid(genreKeyPrefix.size()));
    }
    return QString();
}

QVariantMap showFromMedia(const QJsonObject &media)
{
    const QJsonObject titles = media.value(QStringLiteral("title")).toObject();
    const QString romaji = titles.value(QStringLiteral("romaji")).toString();
    const QString english = titles.value(QStringLiteral("english")).toString();

    QVariantList alternativeTitles;
    if (!romaji.isEmpty()) {
        alternativeTitles.append(romaji);
    }
    if (!english.isEmpty() && english != romaji) {
        alternativeTitles.append(english);
    }

    QStringList genres;
    for (const QJsonValue &genre : media.value(QStringLiteral("genres")).toArray()) {
        genres.append(genre.toString());
    }

    const QString coverUrl = media.value(QStringLiteral("coverImage")).toObject().value(QStringLiteral("extraLarge")).toString();

    QVariantMap show;
    show.insert(QStringLiteral("title"), english.isEmpty() ? romaji : english);
    show.insert(QStringLiteral("query"), romaji.isEmpty() ? english : romaji);
    show.insert(QStringLiteral("index"), 0);
    show.insert(QStringLiteral("alternativeTitles"), alternativeTitles);
    show.insert(QStringLiteral("anilistId"), media.value(QStringLiteral("id")).toInt());
    show.insert(QStringLiteral("coverUrl"), coverUrl);
    show.insert(QStringLiteral("bannerUrl"), media.value(QStringLiteral("bannerImage")).toString());
    show.insert(QStringLiteral("description"), media.value(QStringLiteral("description")).toString());
    show.insert(QStringLiteral("episodesTotal"), media.value(QStringLiteral("episodes")).toInt());
    show.insert(QStringLiteral("score"), media.value(QStringLiteral("averageScore")).toInt());
    show.insert(QStringLiteral("year"), media.value(QStringLiteral("seasonYear")).toInt());
    show.insert(QStringLiteral("genres"), genres);
    show.insert(QStringLiteral("format"), media.value(QStringLiteral("format")).toString());
    return show;
}

QVariantList relatedSeriesFromMedia(const QJsonObject &data)
{
    static const QSet<QString> followedRelations{QStringLiteral("PREQUEL"), QStringLiteral("SEQUEL"), QStringLiteral("PARENT")};
    static const QSet<QString> seriesFormats{QStringLiteral("TV"), QStringLiteral("TV_SHORT"), QStringLiteral("ONA")};

    const QJsonObject root = data.value(QStringLiteral("Media")).toObject();
    QSet<int> seenIds{root.value(QStringLiteral("id")).toInt()};
    QList<QVariantMap> shows;

    const auto collect = [&](const QJsonArray &edges, auto &&self) -> void {
        for (const QJsonValue &edgeValue : edges) {
            const QJsonObject edge = edgeValue.toObject();
            if (!followedRelations.contains(edge.value(QStringLiteral("relationType")).toString())) {
                continue;
            }
            const QJsonObject node = edge.value(QStringLiteral("node")).toObject();
            const int id = node.value(QStringLiteral("id")).toInt();
            if (node.value(QStringLiteral("type")).toString() != QLatin1String("ANIME") || node.value(QStringLiteral("isAdult")).toBool()
                || id <= 0 || seenIds.contains(id)) {
                continue;
            }
            seenIds.insert(id);
            if (seriesFormats.contains(node.value(QStringLiteral("format")).toString())) {
                shows.append(showFromMedia(node));
            }
            self(node.value(QStringLiteral("relations")).toObject().value(QStringLiteral("edges")).toArray(), self);
        }
    };
    collect(root.value(QStringLiteral("relations")).toObject().value(QStringLiteral("edges")).toArray(), collect);

    std::stable_sort(shows.begin(), shows.end(), [](const QVariantMap &left, const QVariantMap &right) {
        return left.value(QStringLiteral("year")).toInt() > right.value(QStringLiteral("year")).toInt();
    });
    QVariantList result;
    result.reserve(shows.size());
    for (const QVariantMap &show : shows) {
        result.append(show);
    }
    return result;
}

QVariantList showsFromAiringSchedules(const QJsonObject &data)
{
    QVariantList shows;
    QSet<int> seenIds;
    const QJsonArray schedules = data.value(QStringLiteral("Page")).toObject().value(QStringLiteral("airingSchedules")).toArray();
    for (const QJsonValue &entry : schedules) {
        const QJsonObject media = entry.toObject().value(QStringLiteral("media")).toObject();
        const int id = media.value(QStringLiteral("id")).toInt();
        if (media.isEmpty() || media.value(QStringLiteral("isAdult")).toBool() || seenIds.contains(id)) {
            continue;
        }
        seenIds.insert(id);
        shows.append(showFromMedia(media));
        if (shows.size() >= PageSize) {
            break;
        }
    }
    return shows;
}

QVariantList showsFromPage(const QJsonObject &data)
{
    QVariantList shows;
    const QJsonArray mediaEntries = data.value(QStringLiteral("Page")).toObject().value(QStringLiteral("media")).toArray();
    for (const QJsonValue &entry : mediaEntries) {
        shows.append(showFromMedia(entry.toObject()));
    }
    return shows;
}
}
