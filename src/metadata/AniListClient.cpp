#include "metadata/AniListClient.h"

#include "metadata/AniListQueries.h"
#include "storage/Storage.h"

#include <QDateTime>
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

    const QJsonObject variables{{QStringLiteral("search"), title}};
    sendGraphQl(AniListQueries::mediaSearch(), variables, [this, title, key](const QJsonObject &data, bool succeeded) {
        if (!succeeded) {
            emit mediaFound(title, QVariantMap());
            return;
        }
        const QJsonObject media = data.value(QStringLiteral("Media")).toObject();
        const QVariantMap show = media.isEmpty() ? QVariantMap() : AniListQueries::showFromMedia(media);
        m_matchCache.insert(key, QJsonObject::fromVariantMap(show));
        Storage::save(m_cachePath, m_matchCache);
        emit mediaFound(title, show);
    });
}

void AniListClient::fetchPage(const QString &key, const QString &mediaArguments)
{
    if (key == QLatin1String("latestEpisodes")) {
        const QJsonObject variables{{QStringLiteral("now"), static_cast<qint64>(QDateTime::currentSecsSinceEpoch())}};
        sendGraphQl(AniListQueries::latestEpisodesQuery(), variables, [this, key](const QJsonObject &data, bool succeeded) {
            emit pageFetched(key, succeeded ? AniListQueries::showsFromAiringSchedules(data) : QVariantList());
        });
        return;
    }
    sendGraphQl(AniListQueries::pageQuery(mediaArguments), QJsonObject(), [this, key](const QJsonObject &data, bool succeeded) {
        emit pageFetched(key, succeeded ? AniListQueries::showsFromPage(data) : QVariantList());
    });
}

void AniListClient::fetchSuggestions(const QString &text, bool newestFirst)
{
    const QJsonObject variables{{QStringLiteral("search"), text}};
    sendGraphQl(AniListQueries::suggestionSearch(newestFirst), variables, [this, text, newestFirst](const QJsonObject &data, bool succeeded) {
        emit suggestionsFetched(text, newestFirst, succeeded ? AniListQueries::showsFromPage(data) : QVariantList());
    });
}

void AniListClient::fetchStreamingEpisodes(int anilistId)
{
    const QJsonObject variables{{QStringLiteral("id"), anilistId}};
    sendGraphQl(AniListQueries::streamingEpisodesQuery(), variables, [this, anilistId](const QJsonObject &data, bool succeeded) {
        const QJsonArray entries = data.value(QStringLiteral("Media")).toObject().value(QStringLiteral("streamingEpisodes")).toArray();
        emit streamingEpisodesFetched(anilistId, succeeded ? entries.toVariantList() : QVariantList());
    });
}

void AniListClient::fetchRelatedSeries(int anilistId)
{
    const QJsonObject variables{{QStringLiteral("id"), anilistId}};
    sendGraphQl(AniListQueries::relatedSeriesQuery(), variables, [this, anilistId](const QJsonObject &data, bool succeeded) {
        emit relatedSeriesFetched(anilistId, succeeded ? AniListQueries::relatedSeriesFromMedia(data) : QVariantList());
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
