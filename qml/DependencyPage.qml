import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: page

    objectName: "dependencyPage"
    focus: true

    property string installLog: ""
    property bool installSucceeded: false

    Connections {
        target: dependencies

        function onInstallFinished(succeeded, log) {
            page.installSucceeded = succeeded
            page.installLog = log
            dependencies.refresh()
        }
    }

    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Escape || event.key === Qt.Key_Backspace) {
            Window.window.goBack()
            event.accepted = true
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    Flickable {
        id: content

        anchors.fill: parent
        contentHeight: column.implicitHeight + 2 * Theme.pageMargin
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {}

        Column {
            id: column

            x: Theme.pageMargin
            y: Theme.pageMargin
            width: content.width - 2 * Theme.pageMargin
            spacing: 18

            Text {
                text: "Dependencies"
                color: Theme.primaryText
                font.pixelSize: 30
                font.bold: true
            }

            Text {
                text: "Distro: " + dependencies.distroName + " (" + dependencies.distroId + ")"
                color: Theme.muted
                font.pixelSize: 15
            }

            Repeater {
                model: dependencies.items

                delegate: Row {
                    required property var modelData

                    spacing: 14

                    Text {
                        width: 120
                        text: modelData.found ? "Found" : (modelData.required ? "Missing" : "Optional")
                        color: modelData.found ? Theme.accent : Theme.secondary
                        font.pixelSize: 15
                        font.bold: true
                    }

                    Text {
                        width: 160
                        text: modelData.name
                        color: Theme.primaryText
                        font.pixelSize: 16
                        font.bold: true
                    }

                    Text {
                        width: column.width - 300
                        text: modelData.purpose
                        color: Theme.muted
                        font.pixelSize: 15
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Text {
                text: "Install command"
                color: Theme.muted
                font.pixelSize: 14
            }

            Rectangle {
                width: column.width
                height: commandText.implicitHeight + 24
                radius: Theme.radius
                color: Theme.surface

                TextEdit {
                    id: commandText

                    anchors.fill: parent
                    anchors.margins: 12
                    readOnly: true
                    selectByMouse: true
                    text: dependencies.installCommand
                    wrapMode: TextEdit.WrapAnywhere
                    font.family: Theme.monospaceFamily
                    font.pixelSize: 15
                    color: Theme.primaryText
                    activeFocusOnTab: true

                    FocusFrame {
                        active: commandText.activeFocus
                    }
                }
            }

            Text {
                width: column.width
                visible: !dependencies.canInstallWithPkexec
                text: "Automatic install is unavailable on this system. Follow the manual steps."
                color: Theme.secondary
                font.pixelSize: 15
                wrapMode: Text.WordWrap
            }

            Row {
                spacing: 12

                Button {
                    id: installButton

                    text: dependencies.installing ? "Installing..." : "Install with pkexec"
                    highlighted: true
                    enabled: dependencies.canInstallWithPkexec && !dependencies.installing && !dependencies.ready
                    activeFocusOnTab: true
                    onClicked: confirmDialog.open()
                    Keys.onReturnPressed: installButton.clicked()

                    FocusFrame {
                        active: installButton.activeFocus
                    }
                }

                Button {
                    id: refreshButton

                    text: "Refresh"
                    activeFocusOnTab: true
                    onClicked: dependencies.refresh()
                    Keys.onReturnPressed: refreshButton.clicked()

                    FocusFrame {
                        active: refreshButton.activeFocus
                    }
                }

                Button {
                    id: continueButton

                    text: "Continue"
                    enabled: dependencies.ready
                    activeFocusOnTab: true
                    onClicked: Window.window.finishDependencyCheck()
                    Keys.onReturnPressed: continueButton.clicked()

                    FocusFrame {
                        active: continueButton.activeFocus
                    }
                }
            }

            Text {
                visible: dependencies.manualSteps !== ""
                text: "Manual steps"
                color: Theme.muted
                font.pixelSize: 14
            }

            Rectangle {
                visible: dependencies.manualSteps !== ""
                width: column.width
                height: manualText.implicitHeight + 24
                radius: Theme.radius
                color: Theme.surface

                TextEdit {
                    id: manualText

                    anchors.fill: parent
                    anchors.margins: 12
                    readOnly: true
                    selectByMouse: true
                    text: dependencies.manualSteps
                    wrapMode: TextEdit.WordWrap
                    font.pixelSize: 15
                    color: Theme.primaryText
                    activeFocusOnTab: true

                    FocusFrame {
                        active: manualText.activeFocus
                    }
                }
            }

            Text {
                visible: page.installLog !== ""
                text: page.installSucceeded ? "Install succeeded" : "Install failed"
                color: page.installSucceeded ? Theme.accent : Theme.secondary
                font.pixelSize: 16
                font.bold: true
            }

            ScrollView {
                visible: page.installLog !== ""
                width: column.width
                height: 240

                TextArea {
                    readOnly: true
                    selectByMouse: true
                    text: page.installLog
                    wrapMode: TextEdit.NoWrap
                    font.family: Theme.monospaceFamily
                    font.pixelSize: 13
                    color: Theme.primaryText
                    background: Rectangle {
                        color: Theme.surface
                        radius: Theme.radius
                    }
                }
            }
        }
    }

    Dialog {
        id: confirmDialog

        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Run install command with pkexec?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: dependencies.runInstall()

        Column {
            spacing: 12

            Text {
                width: 520
                text: "The following command will run with pkexec:"
                color: Theme.primaryText
                wrapMode: Text.WordWrap
            }

            Text {
                width: 520
                text: dependencies.installCommand
                textFormat: Text.PlainText
                font.family: Theme.monospaceFamily
                color: Theme.accent
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
