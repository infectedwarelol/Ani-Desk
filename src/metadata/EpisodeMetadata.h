#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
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
    void fetchKitsuMapping(int anilistId);
    void fetchKitsuEpisodes(int anilistId, const QUrl &url, QVariantList collected, int page);

    AniListClient &m_anilist;
    QNetworkAccessManager m_network;
    QString m_title;
    QStringList m_episodes;
    int m_anilistId = 0;
};
