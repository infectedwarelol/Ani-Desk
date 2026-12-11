import QtQuick
import QtQuick.Controls
import QtQuick.Window

Row {
    id: controls

    required property Window targetWindow

    readonly property bool fullScreen: targetWindow.visibility === Window.FullScreen
    readonly property bool maximized: targetWindow.visibility === Window.Maximized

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

    spacing: Theme.space1

    Repeater {
        model: [
            { label: "–", name: "Minimize" },
            { label: controls.fullScreen ? "⤡" : "⤢", name: controls.fullScreen ? "Exit full screen" : "Full screen" },
            { label: "✕", name: "Close" }
        ]

        delegate: Button {
            id: controlButton

            required property var modelData
            required property int index

            width: Theme.controlHeight
            height: Theme.controlHeight
            flat: true
            text: modelData.label
            font.pixelSize: Theme.fontBody
            activeFocusOnTab: true
            Accessible.name: modelData.name
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: modelData.name
            Keys.onReturnPressed: controlButton.clicked()
            onClicked: {
                if (index === 0) {
                    controls.targetWindow.showMinimized()
                } else if (index === 1) {
                    controls.toggleFullScreen()
                } else {
                    controls.targetWindow.close()
                }
            }

            background: Rectangle {
                radius: Theme.radius
                color: controlButton.hovered
                    ? (controlButton.index === 2 ? Theme.danger : Theme.surfaceRaised)
                    : Theme.scrim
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
