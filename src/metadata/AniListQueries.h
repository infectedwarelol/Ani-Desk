#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace AniListQueries
{
QString mediaSearch();
QString pageQuery(const QString &mediaArguments);
QString streamingEpisodesQuery();
QString suggestionSearch(bool newestFirst);
QString latestEpisodesQuery();
QString relatedSeriesQuery();
QString trendingArguments();
QString popularSeasonArguments();
QString airingNowArguments();
QString topRatedArguments();
QString upcomingArguments();
QString genreArguments(const QString &genre);
QString homeRowArguments(const QString &key);
QVariantMap showFromMedia(const QJsonObject &media);
QVariantList showsFromPage(const QJsonObject &data);
QVariantList showsFromAiringSchedules(const QJsonObject &data);
QVariantList relatedSeriesFromMedia(const QJsonObject &data);
}
