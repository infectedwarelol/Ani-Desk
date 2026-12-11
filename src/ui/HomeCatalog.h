#pragma once

#include "metadata/AniListClient.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

inline const QString trendingRowKey = QStringLiteral("trending");
inline const QString popularSeasonRowKey = QStringLiteral("popularSeason");

struct HomeRow
{
    QString key;
    QString title;
    QString kind = QStringLiteral("poster");
    QVariantList items;
    bool remote = true;
    bool loading = false;
    bool loaded = false;
};

class HomeCatalog final : public QObject
{
    Q_OBJECT

public:
    explicit HomeCatalog(AniListClient &anilist, QObject *parent = nullptr);

    QVariantList rows() const;
    QVariantMap row(const QString &key) const;
    QVariantList itemsFor(const QString &key) const;
    void setLocalItems(const QVariantList &continueWatching, const QVariantList &favorites, const QVariantList &history);
    void loadRow(const QString &key, bool force);

signals:
    void rowsChanged();
    void rowChanged(const QString &key);

private:
    void handlePageFetched(const QString &key, const QVariantList &shows);
    HomeRow *findRow(const QString &key);
    const HomeRow *findRow(const QString &key) const;

    AniListClient &m_anilist;
    QList<HomeRow> m_rows;
};
