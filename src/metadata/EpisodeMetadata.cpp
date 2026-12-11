#include "metadata/EpisodeMetadata.h"

#include "metadata/AniListClient.h"

#include <QHash>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QVariantMap>

namespace
{
const QRegularExpression episodeNumberPattern(QStringLiteral("Episode\\s+(\\d+(\\.\\d+)?)"), QRegularExpression::CaseInsensitiveOption);
const QString titleSeparator = QStringLiteral(" - ");
const QString episodeKey = QStringLiteral("episode");
const QString numberKey = QStringLiteral("number");
const QString titleKey = QStringLiteral("title");
const QString thumbnailUrlKey = QStringLiteral("thumbnailUrl");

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
}
