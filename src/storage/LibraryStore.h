#pragma once

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

struct LibrarySettings
{
    QString mode = QStringLiteral("sub");
    QString quality = QStringLiteral("best");
    bool skipIntro = false;
    double subtitleDelaySeconds = 0.0;
    bool discordPresence = true;
};

class LibraryStore final
{
public:
    static QVariantList favorites();
    static QVariantList history();
    static QVariantList continueWatching();
    static void saveFavorites(const QVariantList &entries);
    static void saveHistory(const QVariantList &entries);
    static void saveContinueWatching(const QVariantList &entries);

    static LibrarySettings settings();
    static void saveSettings(const LibrarySettings &current);
    static const QStringList &qualityChoices();
    static double clampSubtitleDelay(double seconds);

    static QVariantMap findEpisodeEntry(const QVariantList &entries, const QString &title, const QString &episode);
    static QVariantList withoutTitle(const QVariantList &entries, const QString &title);
    static QVariantList recordHistory(const QVariantList &history, const QVariantMap &entry);
    static QVariantList recordContinueWatching(const QVariantList &continued, const QVariantMap &entry, double progress);
};
