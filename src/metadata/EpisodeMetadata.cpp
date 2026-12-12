#include "metadata/EpisodeMetadata.h"

#include "metadata/AniListClient.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QVariantMap>

#include <utility>

namespace
{
const QRegularExpression episodeNumberPattern(QStringLiteral("Episode\\s+(\\d+(\\.\\d+)?)"), QRegularExpression::CaseInsensitiveOption);
const QString titleSeparator = QStringLiteral(" - ");
const QString episodeKey = QStringLiteral("episode");
const QString numberKey = QStringLiteral("number");
const QString titleKey = QStringLiteral("title");
const QString thumbnailUrlKey = QStringLiteral("thumbnailUrl");
const QString kitsuHost = QStringLiteral("kitsu.app");
const QString kitsuApiBase = QStringLiteral("https://kitsu.app/api/edge");
constexpr int KitsuTimeoutMilliseconds = 15000;
constexpr int KitsuMaximumPages = 100;

QNetworkRequest kitsuRequest(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/vnd.api+json");
    request.setTransferTimeout(KitsuTimeoutMilliseconds);
    return request;
}

QJsonObject jsonObjectFrom(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        return QJsonObject();
    }
    return QJsonDocument::fromJson(reply->readAll()).object();
}

QHash<double, QVariantMap> streamingEpisodesByNumber(const QVariantList &streamingEpisodes)
{
    QHash<double, QVariantMap> byNumber;
    for (qsizetype position = 0; position < streamingEpisodes.size(); ++position) {
        const QVariantMap entry = streamingEpisodes.at(position).toMap();
        const QString rawTitle = entry.value(QStringLiteral("title")).toString();
        const QRegularExpressionMatch match = episodeNumberPattern.match(rawTitle);
        const double number = match.hasMatch() ? match.captured(1).toDouble() : position + 1.0;
        if (byNumber.contains(number)) {
            continue;
        }

        const qsizetype separator = rawTitle.indexOf(titleSeparator);
        const QString episodeTitle = separator >= 0 ? rawTitle.mid(separator + titleSeparator.size()).trimmed() : rawTitle.trimmed();
        QVariantMap detail;
        detail.insert(titleKey, episodeTitle);
        detail.insert(thumbnailUrlKey, entry.value(QStringLiteral("thumbnail")).toString());
        byNumber.insert(number, detail);
    }
    return byNumber;
}

QVariantList buildDetails(const QStringList &episodes, const QVariantList &streamingEpisodes)
{
    const QHash<double, QVariantMap> byNumber = streamingEpisodesByNumber(streamingEpisodes);
    QVariantList details;
    details.reserve(episodes.size());
    for (qsizetype position = 0; position < episodes.size(); ++position) {
        bool parsed = false;
        double number = episodes.at(position).toDouble(&parsed);
        if (!parsed) {
            number = position + 1.0;
        }
        const QVariantMap match = byNumber.value(number);

        QVariantMap detail;
        detail.insert(episodeKey, episodes.at(position));
        detail.insert(numberKey, number);
        detail.insert(titleKey, match.value(titleKey, QString()).toString());
        detail.insert(thumbnailUrlKey, match.value(thumbnailUrlKey, QString()).toString());
        details.append(detail);
    }
    return details;
}
}

EpisodeMetadata::EpisodeMetadata(AniListClient &anilist, QObject *parent)
    : QObject(parent)
    , m_anilist(anilist)
{
    connect(&m_anilist, &AniListClient::streamingEpisodesFetched, this, &EpisodeMetadata::handleStreamingEpisodes);
}

void EpisodeMetadata::load(const QString &title, int anilistId, const QStringList &episodes)
{
    m_title = title;
    m_episodes = episodes;
    m_anilistId = anilistId;
    if (anilistId <= 0) {
        emit detailsLoaded(title, buildDetails(episodes, QVariantList()));
        return;
    }
    m_anilist.fetchStreamingEpisodes(anilistId);
}

void EpisodeMetadata::handleStreamingEpisodes(int anilistId, const QVariantList &streamingEpisodes)
{
    if (anilistId != m_anilistId) {
        return;
    }
    emit detailsLoaded(m_title, buildDetails(m_episodes, streamingEpisodes));
    if (streamingEpisodes.isEmpty() && !m_episodes.isEmpty()) {
        fetchKitsuMapping(anilistId);
    }
}

void EpisodeMetadata::fetchKitsuMapping(int anilistId)
{
    QUrl url(kitsuApiBase + QStringLiteral("/mappings"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("filter[externalSite]"), QStringLiteral("anilist/anime"));
    query.addQueryItem(QStringLiteral("filter[externalId]"), QString::number(anilistId));
    query.addQueryItem(QStringLiteral("include"), QStringLiteral("item"));
    url.setQuery(query);

    QNetworkReply *reply = m_network.get(kitsuRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, anilistId]() {
        reply->deleteLater();
        if (anilistId != m_anilistId) {
            return;
        }
        const QJsonArray included = jsonObjectFrom(reply).value(QStringLiteral("included")).toArray();
        for (const QJsonValue &entry : included) {
            const QJsonObject item = entry.toObject();
            if (item.value(QStringLiteral("type")).toString() == QLatin1String("anime")) {
                QUrl episodesUrl(kitsuApiBase + QStringLiteral("/anime/") + item.value(QStringLiteral("id")).toString() + QStringLiteral("/episodes"));
                QUrlQuery episodesQuery;
                episodesQuery.addQueryItem(QStringLiteral("page[limit]"), QStringLiteral("20"));
                episodesQuery.addQueryItem(QStringLiteral("sort"), QStringLiteral("number"));
                episodesUrl.setQuery(episodesQuery);
                fetchKitsuEpisodes(anilistId, episodesUrl, QVariantList(), 0);
                return;
            }
        }
    });
}

void EpisodeMetadata::fetchKitsuEpisodes(int anilistId, const QUrl &url, QVariantList collected, int page)
{
    QNetworkReply *reply = m_network.get(kitsuRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, anilistId, collected = std::move(collected), page]() mutable {
        reply->deleteLater();
        if (anilistId != m_anilistId) {
            return;
        }
        const QJsonObject document = jsonObjectFrom(reply);
        const QJsonArray entries = document.value(QStringLiteral("data")).toArray();
        for (const QJsonValue &entry : entries) {
            const QJsonObject attributes = entry.toObject().value(QStringLiteral("attributes")).toObject();
            const int number = attributes.value(QStringLiteral("number")).toInt();
            if (number <= 0) {
                continue;
            }
            QVariantMap streamingEpisode;
            streamingEpisode.insert(QStringLiteral("title"), QStringLiteral("Episode %1 - %2").arg(number).arg(attributes.value(QStringLiteral("canonicalTitle")).toString()));
            streamingEpisode.insert(QStringLiteral("thumbnail"), attributes.value(QStringLiteral("thumbnail")).toObject().value(QStringLiteral("original")).toString());
            collected.append(streamingEpisode);
        }

        const QUrl nextUrl(document.value(QStringLiteral("links")).toObject().value(QStringLiteral("next")).toString());
        const bool hasMore = !entries.isEmpty() && nextUrl.isValid() && nextUrl.scheme() == QLatin1String("https")
            && nextUrl.host() == kitsuHost && collected.size() < m_episodes.size() && page + 1 < KitsuMaximumPages;
        if (hasMore) {
            fetchKitsuEpisodes(anilistId, nextUrl, std::move(collected), page + 1);
            return;
        }
        if (!collected.isEmpty()) {
            emit detailsLoaded(m_title, buildDetails(m_episodes, collected));
        }
    });
}
