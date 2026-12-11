#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace AniListQueries
{
QString mediaSearch();
QString trendingPage();
QString popularPage();
QVariantMap showFromMedia(const QJsonObject &media);
QVariantList showsFromPage(const QJsonObject &data);
}
