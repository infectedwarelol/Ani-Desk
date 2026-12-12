#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class AniListClient final : public QObject
{
    Q_OBJECT

public:
    explicit AniListClient(QObject *parent = nullptr);

    void searchMedia(const QString &title);
    void fetchPage(const QString &key, const QString &mediaArguments);
    void fetchStreamingEpisodes(int anilistId);
    void fetchRelatedSeries(int anilistId);
    void fetchSuggestions(const QString &text, bool newestFirst);

signals:
    void mediaFound(const QString &title, const QVariantMap &show);
    void pageFetched(const QString &key, const QVariantList &shows);
    void streamingEpisodesFetched(int anilistId, const QVariantList &streamingEpisodes);
    void relatedSeriesFetched(int anilistId, const QVariantList &shows);
    void suggestionsFetched(const QString &text, bool newestFirst, const QVariantList &shows);

private:
    using GraphQlHandler = std::function<void(const QJsonObject &data, bool succeeded)>;

    void sendGraphQl(const QString &query, const QJsonObject &variables, GraphQlHandler handler);

    QNetworkAccessManager m_network;
    QString m_cachePath;
    QJsonObject m_matchCache;
};
