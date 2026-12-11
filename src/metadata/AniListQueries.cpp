#include "metadata/AniListQueries.h"

#include <QDate>
#include <QJsonArray>

namespace
{
constexpr int PageSize = 20;
const QString mediaFields = QStringLiteral("id idMal title { romaji english } description coverImage { extraLarge } bannerImage episodes averageScore seasonYear");

QString currentSeasonArguments()
{
    const QDate today = QDate::currentDate();
    const int month = today.month();
    int seasonYear = today.year();
    QString season;
    if (month == 12) {
        season = QStringLiteral("WINTER");
        ++seasonYear;
    } else if (month <= 2) {
        season = QStringLiteral("WINTER");
    } else if (month <= 5) {
        season = QStringLiteral("SPRING");
    } else if (month <= 8) {
        season = QStringLiteral("SUMMER");
    } else {
        season = QStringLiteral("FALL");
    }
    return QStringLiteral("season: %1, seasonYear: %2").arg(season).arg(seasonYear);
}

QString pageQuery(const QString &mediaArguments)
{
    return QStringLiteral("query { Page(perPage: %1) { media(%2, type: ANIME) { %3 } } }")
        .arg(QString::number(PageSize), mediaArguments, mediaFields);
}
}

namespace AniListQueries
{
QString mediaSearch()
{
    return QStringLiteral("query ($search: String) { Media(search: $search, type: ANIME) { %1 } }").arg(mediaFields);
}

QString trendingPage()
{
    return pageQuery(QStringLiteral("sort: TRENDING_DESC"));
}

QString popularPage()
{
    return pageQuery(QStringLiteral("sort: POPULARITY_DESC, ") + currentSeasonArguments());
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
    return show;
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
