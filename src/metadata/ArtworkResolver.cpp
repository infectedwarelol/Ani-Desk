#include "metadata/ArtworkResolver.h"

#include <QStringList>

namespace
{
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
}

ArtworkResolver::ArtworkResolver(AniListClient &anilist, QObject *parent)
    : QObject(parent)
    , m_anilist(anilist)
{
    connect(&m_anilist, &AniListClient::mediaFound, this, &ArtworkResolver::handleMediaFound);
}

void ArtworkResolver::resolve(const QVariantList &shows)
{
    m_pendingShows = shows;
    m_awaitingTitles.clear();
    for (const QVariant &entry : shows) {
        const QString title = entry.toMap().value(QStringLiteral("title")).toString();
        if (!m_mediaByTitle.contains(title)) {
            m_awaitingTitles.insert(title);
        }
    }

    if (m_awaitingTitles.isEmpty()) {
        finish();
        return;
    }

    emit lookupStarted();
    const QSet<QString> titles = m_awaitingTitles;
    for (const QString &title : titles) {
        m_anilist.searchMedia(title);
    }
}

void ArtworkResolver::cancel()
{
    m_pendingShows.clear();
    m_awaitingTitles.clear();
}

void ArtworkResolver::handleMediaFound(const QString &title, const QVariantMap &media)
{
    m_mediaByTitle.insert(title, media);
    if (m_awaitingTitles.isEmpty()) {
        return;
    }
    m_awaitingTitles.remove(title);
    if (m_awaitingTitles.isEmpty()) {
        finish();
    }
}

void ArtworkResolver::finish()
{
    QVariantList shows;
    for (const QVariant &entry : m_pendingShows) {
        QVariantMap show = entry.toMap();
        const QVariantMap media = m_mediaByTitle.value(show.value(QStringLiteral("title")).toString());
        for (const QString &key : artworkKeys) {
            if (media.contains(key)) {
                show.insert(key, media.value(key));
            }
        }
        shows.append(show);
    }
    m_pendingShows.clear();
    m_awaitingTitles.clear();
    emit lookupFinished(shows);
}
