#pragma once

#include <QJsonValue>
#include <QString>

class Storage final
{
public:
    static QJsonValue load(const QString &filePath);
    static bool save(const QString &filePath, const QJsonValue &value);
    static QString dataFilePath(const QString &fileName);
    static QString configFilePath(const QString &fileName);
    static QString cacheDirectory();
};
