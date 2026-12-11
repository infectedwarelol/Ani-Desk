#include "AniListClient.h"

#include "Storage.h"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

#include <utility>

namespace
{
const QString endpointUrl = QStringLiteral("https://graphql.anilist.co");
const QString matchCacheFileName = QStringLiteral("anilist_matches.json");
constexpr int TransferTimeoutMilliseconds = 15000;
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

AniListClient::AniListClient(QObject *parent)
    : QObject(parent)
    , m_cachePath(Storage::dataFilePath(matchCacheFileName))
    , m_matchCache(Storage::load(m_cachePath).toObject())
{
}

void AniListClient::searchMedia(const QString &title)
{
    const QString key = title.trimmed().toLower();
    if (key.isEmpty()) {
        emit mediaFound(title, QVariantMap());
        return;
    }
    if (m_matchCache.contains(key)) {
        emit mediaFound(title, m_matchCache.value(key).toObject().toVariantMap());
        return;
    }

    const QString query = QStringLiteral("query ($search: String) { Media(search: $search, type: ANIME) { %1 } }").arg(mediaFields);
    const QJsonObject variables{{QStringLiteral("search"), title}};
    sendGraphQl(query, variables, [this, title, key](const QJsonObject &data, bool succeeded) {
        if (!succeeded) {
            emit mediaFound(title, QVariantMap());
            return;
        }
        const QJsonObject media = data.value(QStringLiteral("Media")).toObject();
        const QVariantMap show = media.isEmpty() ? QVariantMap() : showFromMedia(media);
        m_matchCache.insert(key, QJsonObject::fromVariantMap(show));
        Storage::save(m_cachePath, m_matchCache);
        emit mediaFound(title, show);
    });
}

void AniListClient::fetchTrending()
{
    sendGraphQl(pageQuery(QStringLiteral("sort: TRENDING_DESC")), QJsonObject(), [this](const QJsonObject &data, bool succeeded) {
        emit trendingFetched(succeeded ? showsFromPage(data) : QVariantList());
    });
}

void AniListClient::fetchPopular()
{
    const QString arguments = QStringLiteral("sort: POPULARITY_DESC, ") + currentSeasonArguments();
    sendGraphQl(pageQuery(arguments), QJsonObject(), [this](const QJsonObject &data, bool succeeded) {
        emit popularFetched(succeeded ? showsFromPage(data) : QVariantList());
    });
}

void AniListClient::sendGraphQl(const QString &query, const QJsonObject &variables, GraphQlHandler handler)
{
    QNetworkRequest request{QUrl(endpointUrl)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(TransferTimeoutMilliseconds);

    const QJsonObject body{{QStringLiteral("query"), query}, {QStringLiteral("variables"), variables}};
    QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, handler = std::move(handler)]() {
        reply->deleteLater();
        const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
        const bool notFound = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 404;
        if (!document.isObject() || (reply->error() != QNetworkReply::NoError && !notFound)) {
            handler(QJsonObject(), false);
            return;
        }
        handler(document.object().value(QStringLiteral("data")).toObject(), true);
    });
}
