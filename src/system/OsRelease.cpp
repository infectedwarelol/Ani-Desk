#include "system/OsRelease.h"

#include <QFile>

namespace OsRelease
{
QHash<QString, QString> read()
{
    QHash<QString, QString> values;
    QFile file(QStringLiteral("/etc/os-release"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return values;
    }
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        const qsizetype separator = line.indexOf(QLatin1Char('='));
        if (separator <= 0) {
            continue;
        }
        QString value = line.mid(separator + 1);
        value.remove(QLatin1Char('"'));
        values.insert(line.left(separator), value);
    }
    return values;
}
}
