import QtQuick
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: titleBar

    required property Window targetWindow

    readonly property bool fullScreen: targetWindow.visibility === Window.FullScreen
    readonly property bool maximized: targetWindow.visibility === Window.Maximized
    readonly property int buttonWidth: 46

    function toggleFullScreen() {
        if (fullScreen) {
            targetWindow.showNormal()
        } else {
            targetWindow.showFullScreen()
        }
    }

    function toggleMaximized() {
        if (maximized || fullScreen) {
            targetWindow.showNormal()
        } else {
            targetWindow.showMaximized()
        }
    }

    implicitHeight: Theme.space4
    color: "#000000"
    visible: !fullScreen

    DragHandler {
        target: null
        onActiveChanged: {
            if (active) {
                titleBar.targetWindow.startSystemMove()
            }
        }
    }

    TapHandler {
        onDoubleTapped: titleBar.toggleMaximized()
    }

    Text {
        anchors.centerIn: parent
        text: titleBar.targetWindow.title
        color: Theme.primaryText
        font.pixelSize: Theme.fontCaption
    }

    Row {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        Repeater {
            model: [
                { glyph: "—", name: "Minimize" },
                { glyph: titleBar.maximized ? "❐" : "☐", name: titleBar.maximized ? "Restore" : "Maximize" },
                { glyph: "✕", name: "Close" }
            ]

            delegate: Button {
                id: controlButton

                required property var modelData
                required property int index

                width: titleBar.buttonWidth
                height: titleBar.height
                text: modelData.glyph
                font.pixelSize: Theme.fontCaption
                activeFocusOnTab: true
                Accessible.name: modelData.name
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: modelData.name
                Keys.onReturnPressed: controlButton.clicked()
                onClicked: {
                    if (index === 0) {
                        titleBar.targetWindow.showMinimized()
                    } else if (index === 1) {
                        titleBar.toggleMaximized()
                    } else {
                        titleBar.targetWindow.close()
                    }
                }

                background: Rectangle {
                    color: controlButton.down || controlButton.hovered
                        ? (controlButton.index === 2 ? Theme.danger : Theme.surfaceRaised)
                        : "transparent"
                }

                contentItem: Text {
                    text: controlButton.text
                    color: Theme.primaryText
                    font: controlButton.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                FocusFrame {
                    active: controlButton.activeFocus
                }
            }
        }
    }
}
