import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: page

    objectName: "dependencyPage"
    focus: true

    property string installLog: ""
    property bool installSucceeded: false
    readonly property int topOffset: Window.window.navVisible ? Theme.navHeight : 0
    readonly property bool scrolled: content.contentY - content.originY > 0

    function focusContent() {
        if (dependencies.ready)
            continueButton.forceActiveFocus()
        else
            refreshButton.forceActiveFocus()
    }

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
        } else if (event.key === Qt.Key_Up && Window.window.navVisible) {
            Window.window.focusNav()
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
        contentHeight: column.implicitHeight + page.topOffset + 2 * Theme.pageMargin
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {}

        Column {
            id: column

            x: Theme.pageMargin
            y: page.topOffset + Theme.pageMargin
            width: content.width - 2 * Theme.pageMargin
            spacing: Theme.space2

            Text {
                text: "Dependencies"
                color: Theme.primaryText
                font.pixelSize: Theme.fontHeading
                font.weight: Theme.weightStrong
            }

            Text {
                text: "Distro: " + dependencies.distroName + " (" + dependencies.distroId + ")"
                color: Theme.muted
                font.pixelSize: Theme.fontLabel
            }

            Repeater {
                model: dependencies.items

                delegate: Row {
                    required property var modelData

                    spacing: Theme.space2

                    Text {
                        width: 128
                        text: modelData.found ? "Found" : (modelData.required ? "Missing" : "Optional")
                        color: modelData.found ? Theme.accent : Theme.secondary
                        font.pixelSize: Theme.fontLabel
                        font.weight: Theme.weightStrong
                    }

                    Text {
                        width: 160
                        text: modelData.name
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontBody
                        font.weight: Theme.weightStrong
                    }

                    Text {
                        width: column.width - 320
                        text: modelData.purpose
                        color: Theme.muted
                        font.pixelSize: Theme.fontLabel
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Text {
                text: "Install command"
                color: Theme.muted
                font.pixelSize: Theme.fontLabel
            }

            Rectangle {
                width: column.width
                height: commandText.implicitHeight + 2 * Theme.space2
                radius: Theme.radius
                color: Theme.surface

                TextEdit {
                    id: commandText

                    anchors.fill: parent
                    anchors.margins: Theme.space2
                    readOnly: true
                    selectByMouse: true
                    text: dependencies.installCommand
                    wrapMode: TextEdit.WrapAnywhere
                    font.family: Theme.monospaceFamily
                    font.pixelSize: Theme.fontLabel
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
                font.pixelSize: Theme.fontLabel
                wrapMode: Text.WordWrap
            }

            Row {
                spacing: Theme.space2

                Button {
                    id: installButton

                    text: dependencies.installing ? "Installing" : "Install with pkexec"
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
                font.pixelSize: Theme.fontLabel
            }

            Rectangle {
                visible: dependencies.manualSteps !== ""
                width: column.width
                height: manualText.implicitHeight + 2 * Theme.space2
                radius: Theme.radius
                color: Theme.surface

                TextEdit {
                    id: manualText

                    anchors.fill: parent
                    anchors.margins: Theme.space2
                    readOnly: true
                    selectByMouse: true
                    text: dependencies.manualSteps
                    wrapMode: TextEdit.WordWrap
                    font.pixelSize: Theme.fontLabel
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
                font.pixelSize: Theme.fontBody
                font.weight: Theme.weightStrong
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
                    font.pixelSize: Theme.fontCaption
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
            spacing: Theme.space2

            Text {
                width: 520
                text: "The following command will run with pkexec:"
                color: Theme.primaryText
                font.pixelSize: Theme.fontBody
                wrapMode: Text.WordWrap
            }

            Text {
                width: 520
                text: dependencies.installCommand
                textFormat: Text.PlainText
                font.family: Theme.monospaceFamily
                font.pixelSize: Theme.fontLabel
                color: Theme.accent
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
