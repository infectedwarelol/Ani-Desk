#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class AniListClient;

class EpisodeMetadata final : public QObject
{
    Q_OBJECT

public:
    explicit EpisodeMetadata(AniListClient &anilist, QObject *parent = nullptr);

    void load(const QString &title, int anilistId, const QStringList &episodes);

signals:
    void detailsLoaded(const QString &title, const QVariantList &details);

private:
    void handleStreamingEpisodes(int anilistId, const QVariantList &streamingEpisodes);

    AniListClient &m_anilist;
    QString m_title;
    QStringList m_episodes;
    int m_anilistId = 0;
};
