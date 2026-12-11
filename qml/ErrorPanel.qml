import QtQuick
import QtQuick.Controls

Popup {
    id: panel

    property var errorInfo: ({})
    property bool showDetails: false
    readonly property bool dependencyKind: errorInfo.kind === "missingBinary" || errorInfo.kind === "missingDependency"

    signal dependencyCheckRequested()

    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: 640
    padding: 24

    onOpened: showDetails = false

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
    }

    Column {
        width: panel.width - panel.leftPadding - panel.rightPadding
        spacing: 16

        Text {
            width: parent.width
            text: panel.errorInfo.title || "Error"
            color: Theme.primaryText
            font.pixelSize: 24
            font.bold: true
            wrapMode: Text.WordWrap
        }

        Text {
            width: parent.width
            text: panel.errorInfo.message || ""
            color: Theme.muted
            font.pixelSize: 16
            wrapMode: Text.WordWrap
        }

        Row {
            spacing: 12

            Button {
                id: detailsButton

                text: panel.showDetails ? "Hide details" : "Show details"
                activeFocusOnTab: true
                onClicked: panel.showDetails = !panel.showDetails
                Keys.onReturnPressed: detailsButton.clicked()

                FocusFrame {
                    active: detailsButton.activeFocus
                }
            }
        }

        ScrollView {
            width: parent.width
            height: 220
            visible: panel.showDetails

            TextArea {
                readOnly: true
                selectByMouse: true
                text: panel.errorInfo.stderr || ""
                wrapMode: TextEdit.NoWrap
                font.family: Theme.monospaceFamily
                font.pixelSize: 13
                color: Theme.primaryText
                background: Rectangle {
                    color: Theme.background
                    radius: Theme.radius
                }
            }
        }

        Row {
            spacing: 12

            Button {
                id: dependencyButton

                visible: panel.dependencyKind
                text: "Open dependency check"
                highlighted: true
                activeFocusOnTab: true
                onClicked: {
                    panel.close()
                    panel.dependencyCheckRequested()
                }
                Keys.onReturnPressed: dependencyButton.clicked()

                FocusFrame {
                    active: dependencyButton.activeFocus
                }
            }

            Button {
                id: closeButton

                text: "Close"
                activeFocusOnTab: true
                onClicked: panel.close()
                Keys.onReturnPressed: closeButton.clicked()

                FocusFrame {
                    active: closeButton.activeFocus
                }
            }
        }
    }
}
