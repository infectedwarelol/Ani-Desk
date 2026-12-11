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
    void fetchTrending();
    void fetchPopular();

signals:
    void mediaFound(const QString &title, const QVariantMap &show);
    void trendingFetched(const QVariantList &shows);
    void popularFetched(const QVariantList &shows);

private:
    using GraphQlHandler = std::function<void(const QJsonObject &data, bool succeeded)>;

    void sendGraphQl(const QString &query, const QJsonObject &variables, GraphQlHandler handler);

    QNetworkAccessManager m_network;
    QString m_cachePath;
    QJsonObject m_matchCache;
};
