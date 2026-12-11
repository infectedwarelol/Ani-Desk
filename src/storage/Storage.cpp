#include "storage/Storage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace
{
QString ensureDirectory(QStandardPaths::StandardLocation location)
{
    const QString directory = QStandardPaths::writableLocation(location);
    QDir().mkpath(directory);
    return directory;
}
}

QJsonValue Storage::load(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QJsonValue();
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (document.isArray()) {
        return document.array();
    }
    if (document.isObject()) {
        return document.object();
    }
    return QJsonValue();
}

bool Storage::save(const QString &filePath, const QJsonValue &value)
{
    QDir().mkpath(QFileInfo(filePath).absolutePath());
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    const QJsonDocument document = value.isArray() ? QJsonDocument(value.toArray()) : QJsonDocument(value.toObject());
    file.write(document.toJson(QJsonDocument::Indented));
    return file.commit();
}

QString Storage::dataFilePath(const QString &fileName)
{
    return ensureDirectory(QStandardPaths::AppDataLocation) + QLatin1Char('/') + fileName;
}

QString Storage::configFilePath(const QString &fileName)
{
    return ensureDirectory(QStandardPaths::AppConfigLocation) + QLatin1Char('/') + fileName;
}

QString Storage::cacheDirectory()
{
    return ensureDirectory(QStandardPaths::CacheLocation);
}
