#include "input/GamepadInput.h"

#ifdef Q_OS_LINUX
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QSocketNotifier>

#include <cerrno>
#include <fcntl.h>
#include <linux/joystick.h>
#include <unistd.h>
#include <utility>

namespace
{
constexpr int MaximumJoystickIndex = 8;
constexpr int RescanIntervalMilliseconds = 3000;
constexpr int AxisDeadZone = 16000;

int directionFromAxisValue(int value)
{
    if (value > AxisDeadZone) {
        return 1;
    }
    if (value < -AxisDeadZone) {
        return -1;
    }
    return 0;
}

int buttonKey(int buttonNumber)
{
    switch (buttonNumber) {
    case 0:
        return Qt::Key_Return;
    case 1:
        return Qt::Key_Escape;
    case 2:
        return Qt::Key_F;
    case 3:
        return Qt::Key_Slash;
    case 4:
        return Qt::Key_PageUp;
    case 5:
        return Qt::Key_PageDown;
    case 7:
        return Qt::Key_Menu;
    default:
        return 0;
    }
}

int axisKey(int axisNumber, int direction)
{
    const bool horizontal = axisNumber == 0 || axisNumber == 6;
    const bool vertical = axisNumber == 1 || axisNumber == 7;
    if (horizontal) {
        return direction > 0 ? Qt::Key_Right : Qt::Key_Left;
    }
    if (vertical) {
        return direction > 0 ? Qt::Key_Down : Qt::Key_Up;
    }
    return 0;
}
}

GamepadInput::GamepadInput(QObject *parent)
    : QObject(parent)
{
    connect(&m_rescanTimer, &QTimer::timeout, this, &GamepadInput::scanDevices);
    m_rescanTimer.start(RescanIntervalMilliseconds);
    scanDevices();
}

GamepadInput::~GamepadInput()
{
    for (const Device &device : std::as_const(m_devices)) {
        ::close(device.fileDescriptor);
    }
}

void GamepadInput::scanDevices()
{
    for (int index = 0; index < MaximumJoystickIndex; ++index) {
        const QString path = QStringLiteral("/dev/input/js%1").arg(index);
        if (m_devices.contains(path) || !QFileInfo::exists(path)) {
            continue;
        }
        const QByteArray encodedPath = QFile::encodeName(path);
        const int fileDescriptor = ::open(encodedPath.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fileDescriptor < 0) {
            continue;
        }
        auto *notifier = new QSocketNotifier(fileDescriptor, QSocketNotifier::Read, this);
        m_devices.insert(path, Device{fileDescriptor, notifier, {}});
        connect(notifier, &QSocketNotifier::activated, this, [this, path]() {
            readEvents(path);
        });
    }
}

void GamepadInput::readEvents(const QString &path)
{
    auto found = m_devices.find(path);
    if (found == m_devices.end()) {
        return;
    }
    js_event event{};
    while (true) {
        const ssize_t bytesRead = ::read(found->fileDescriptor, &event, sizeof(event));
        if (bytesRead == static_cast<ssize_t>(sizeof(event))) {
            handleEvent(*found, event);
            continue;
        }
        if (bytesRead < 0 && (errno == EAGAIN || errno == EINTR)) {
            return;
        }
        dropDevice(path);
        return;
    }
}

void GamepadInput::dropDevice(const QString &path)
{
    const Device device = m_devices.take(path);
    if (device.notifier) {
        device.notifier->setEnabled(false);
        device.notifier->deleteLater();
    }
    if (device.fileDescriptor >= 0) {
        ::close(device.fileDescriptor);
    }
}

void GamepadInput::handleEvent(Device &device, const js_event &event)
{
    const bool initialState = (event.type & JS_EVENT_INIT) != 0;
    const int eventKind = event.type & ~JS_EVENT_INIT;

    if (eventKind == JS_EVENT_BUTTON) {
        const int key = buttonKey(event.number);
        if (key != 0 && !initialState) {
            sendKey(key, event.value != 0 ? QEvent::KeyPress : QEvent::KeyRelease);
        }
        return;
    }

    if (eventKind != JS_EVENT_AXIS || event.number >= static_cast<int>(device.axisDirections.size())) {
        return;
    }

    const int direction = directionFromAxisValue(event.value);
    const int previousDirection = device.axisDirections[event.number];
    if (direction == previousDirection) {
        return;
    }
    device.axisDirections[event.number] = direction;
    if (initialState) {
        return;
    }
    if (previousDirection != 0) {
        sendKey(axisKey(event.number, previousDirection), QEvent::KeyRelease);
    }
    if (direction != 0) {
        sendKey(axisKey(event.number, direction), QEvent::KeyPress);
    }
}

void GamepadInput::sendKey(int key, QEvent::Type type)
{
    QObject *target = QGuiApplication::focusObject();
    if (key == 0 || !target) {
        return;
    }
    QCoreApplication::postEvent(target, new QKeyEvent(type, key, Qt::NoModifier));
}

#else

GamepadInput::GamepadInput(QObject *parent)
    : QObject(parent)
{
}

GamepadInput::~GamepadInput() = default;

#endif
