#pragma once

#include "metadata/AniListClient.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class ArtworkResolver final : public QObject
{
    Q_OBJECT

public:
    explicit ArtworkResolver(AniListClient &anilist, QObject *parent = nullptr);

    void resolve(const QVariantList &shows);
    void cancel();

signals:
    void lookupStarted();
    void lookupFinished(const QVariantList &shows);

private:
    void handleMediaFound(const QString &title, const QVariantMap &media);
    void finish();

    AniListClient &m_anilist;
    QVariantList m_pendingShows;
    QSet<QString> m_awaitingTitles;
    QHash<QString, QVariantMap> m_mediaByTitle;
};
