import QtQuick

Rectangle {
    property bool active: false

    anchors.fill: parent
    anchors.margins: -Theme.focusWidth
    color: "transparent"
    border.width: Theme.focusWidth
    border.color: Theme.accent
    radius: Theme.radius
    visible: active
    z: 10
}
