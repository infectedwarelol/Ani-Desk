#include "backend/MpvIpcWatcher.h"

#include <QJsonDocument>
#include <QJsonObject>

namespace
{
constexpr qsizetype MaximumBufferedBytes = 1024 * 1024;
const QByteArray observeTimePosition = QByteArrayLiteral("{\"command\":[\"observe_property\",1,\"time-pos\"]}\n");
const QByteArray observeDuration = QByteArrayLiteral("{\"command\":[\"observe_property\",2,\"duration\"]}\n");
const QByteArray observeSubtitleDelay = QByteArrayLiteral("{\"command\":[\"observe_property\",3,\"sub-delay\"]}\n");
const QByteArray observePause = QByteArrayLiteral("{\"command\":[\"observe_property\",4,\"pause\"]}\n");
}

MpvIpcWatcher::MpvIpcWatcher(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QLocalSocket::connected, this, [this]() {
        m_socket.write(observeTimePosition);
        m_socket.write(observeDuration);
        m_socket.write(observeSubtitleDelay);
        m_socket.write(observePause);
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &MpvIpcWatcher::handleReadyRead);
}

void MpvIpcWatcher::connectToSocket(const QString &socketPath)
{
    m_socket.connectToServer(socketPath);
}

double MpvIpcWatcher::positionSeconds() const
{
    return m_positionSeconds;
}

double MpvIpcWatcher::durationSeconds() const
{
    return m_durationSeconds;
}

bool MpvIpcWatcher::hasSubtitleDelay() const
{
    return m_hasSubtitleDelay;
}

double MpvIpcWatcher::subtitleDelaySeconds() const
{
    return m_subtitleDelaySeconds;
}

void MpvIpcWatcher::handleReadyRead()
{
    m_buffer.append(m_socket.readAll());
    if (m_buffer.size() > MaximumBufferedBytes) {
        m_buffer.clear();
        return;
    }
    qsizetype newlineIndex = m_buffer.indexOf('\n');
    while (newlineIndex >= 0) {
        processLine(m_buffer.left(newlineIndex));
        m_buffer.remove(0, newlineIndex + 1);
        newlineIndex = m_buffer.indexOf('\n');
    }
}

void MpvIpcWatcher::processLine(const QByteArray &line)
{
    const QJsonObject message = QJsonDocument::fromJson(line).object();
    if (message.value(QStringLiteral("event")).toString() != QLatin1String("property-change")) {
        return;
    }
    const QString propertyName = message.value(QStringLiteral("name")).toString();
    const QJsonValue value = message.value(QStringLiteral("data"));
    if (propertyName == QLatin1String("pause")) {
        if (value.isBool()) {
            m_paused = value.toBool();
            emit playbackStateChanged(m_positionSeconds, m_durationSeconds, m_paused);
        }
        return;
    }
    if (!value.isDouble()) {
        return;
    }
    if (propertyName == QLatin1String("time-pos")) {
        m_positionSeconds = value.toDouble();
    } else if (propertyName == QLatin1String("duration")) {
        m_durationSeconds = value.toDouble();
    } else if (propertyName == QLatin1String("sub-delay")) {
        m_subtitleDelaySeconds = value.toDouble();
        m_hasSubtitleDelay = true;
        return;
    } else {
        return;
    }
    emit playbackStateChanged(m_positionSeconds, m_durationSeconds, m_paused);
}
