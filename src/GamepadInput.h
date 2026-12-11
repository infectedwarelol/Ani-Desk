#pragma once

#include <QEvent>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>

#include <array>

struct js_event;
class QSocketNotifier;

class GamepadInput final : public QObject
{
    Q_OBJECT

public:
    explicit GamepadInput(QObject *parent = nullptr);
    ~GamepadInput() override;

private:
    struct Device
    {
        int fileDescriptor = -1;
        QSocketNotifier *notifier = nullptr;
        std::array<int, 8> axisDirections{};
    };

    void scanDevices();
    void readEvents(const QString &path);
    void dropDevice(const QString &path);
    void handleEvent(Device &device, const js_event &event);
    static void sendKey(int key, QEvent::Type type);

    QHash<QString, Device> m_devices;
    QTimer m_rescanTimer;
};
