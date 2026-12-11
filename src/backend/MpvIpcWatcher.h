#pragma once

#include <QByteArray>
#include <QLocalSocket>
#include <QObject>
#include <QString>

class MpvIpcWatcher final : public QObject
{
    Q_OBJECT

public:
    explicit MpvIpcWatcher(QObject *parent = nullptr);

    void connectToSocket(const QString &socketPath);
    double positionSeconds() const;
    double durationSeconds() const;

private:
    void handleReadyRead();
    void processLine(const QByteArray &line);

    QLocalSocket m_socket;
    QByteArray m_buffer;
    double m_positionSeconds = 0.0;
    double m_durationSeconds = 0.0;
};
