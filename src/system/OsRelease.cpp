#include "system/OsRelease.h"

#include <QFile>
#include <QSysInfo>

namespace OsRelease
{
QHash<QString, QString> read()
{
#ifdef Q_OS_WIN
    return QHash<QString, QString>{
        {QStringLiteral("ID"), QStringLiteral("windows")},
        {QStringLiteral("PRETTY_NAME"), QSysInfo::prettyProductName()},
    };
#else
    QHash<QString, QString> values;
    QFile file(QStringLiteral("/etc/os-release"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        file.setFileName(QStringLiteral("/usr/lib/os-release"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return values;
        }
    }
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        const qsizetype separator = line.indexOf(QLatin1Char('='));
        if (separator <= 0) {
            continue;
        }
        if (line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        QString value = line.mid(separator + 1);
        value.remove(QLatin1Char('"'));
        value.remove(QLatin1Char('\''));
        values.insert(line.left(separator), value);
    }
    return values;
#endif
}
}
