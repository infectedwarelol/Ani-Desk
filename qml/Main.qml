import QtQuick
import QtQuick.Controls
import QtQuick.Window

ApplicationWindow {
    id: window

    width: 1280
    height: 800
    minimumWidth: 960
    minimumHeight: 600
    visible: true
    title: "Ani-Desk"
    color: Theme.background

    palette.window: Theme.background
    palette.windowText: Theme.primaryText
    palette.base: Theme.surface
    palette.text: Theme.primaryText
    palette.button: Theme.surface
    palette.buttonText: Theme.primaryText
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.background
    palette.placeholderText: Theme.muted

    readonly property Component homePage: Component { HomePage {} }
    readonly property Component searchPage: Component { SearchPage {} }
    readonly property Component detailPage: Component { DetailPage {} }
    readonly property Component dependencyPage: Component { DependencyPage {} }

    function currentPageName() {
        return stack.currentItem ? stack.currentItem.objectName : ""
    }

    function showDetail(show, autoPlay) {
        stack.push(window.detailPage, { show: show, autoPlay: autoPlay === true })
    }

    function showSearch() {
        if (currentPageName() !== "searchPage") {
            stack.push(window.searchPage)
        }
    }

    function showDependencies() {
        if (currentPageName() !== "dependencyPage") {
            stack.push(window.dependencyPage)
        }
    }

    function finishDependencyCheck() {
        if (stack.depth > 1) {
            stack.pop()
        } else {
            stack.replace(window.homePage)
        }
    }

    function goBack() {
        if (stack.depth > 1) {
            stack.pop()
        }
    }

    function openSettings() {
        settingsPopup.open()
    }

    StackView {
        id: stack

        anchors.fill: parent
        initialItem: dependencies.ready ? window.homePage : window.dependencyPage

        Keys.onMenuPressed: function (event) {
            window.openSettings()
            event.accepted = true
        }

        Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Slash || (event.key === Qt.Key_F && (event.modifiers & Qt.ControlModifier))) {
                window.showSearch()
                event.accepted = true
            }
        }
    }

    Rectangle {
        id: busyOverlay

        anchors.fill: parent
        color: Theme.scrim
        visible: library.busy
        z: 100

        onVisibleChanged: {
            if (visible) {
                cancelButton.forceActiveFocus()
            }
        }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }

        Column {
            anchors.centerIn: parent
            spacing: Theme.space2

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: busyOverlay.visible
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: library.busyMessage
                color: Theme.primaryText
                font.pixelSize: Theme.fontTitle
            }

            Button {
                id: cancelButton

                anchors.horizontalCenter: parent.horizontalCenter
                text: "Cancel"
                activeFocusOnTab: true
                onClicked: library.cancel()
                Keys.onReturnPressed: cancelButton.clicked()

                FocusFrame {
                    active: cancelButton.activeFocus
                }
            }
        }
    }

    Connections {
        target: library

        function onBackendFailed(errorInfo) {
            errorPanel.errorInfo = errorInfo
            errorPanel.open()
        }
    }

    ErrorPanel {
        id: errorPanel

        onDependencyCheckRequested: window.showDependencies()
    }

    Popup {
        id: settingsPopup

        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        width: 464
        padding: Theme.space3
        height: settingsColumn.implicitHeight + topPadding + bottomPadding

        onOpened: modeBox.forceActiveFocus()

        background: Rectangle {
            color: Theme.surface
            radius: Theme.radius
        }

        Column {
            id: settingsColumn

            width: settingsPopup.width - settingsPopup.leftPadding - settingsPopup.rightPadding
            spacing: Theme.space3

            Text {
                text: "Settings"
                color: Theme.primaryText
                font.pixelSize: Theme.fontHeading
                font.weight: Theme.weightStrong
            }

            Grid {
                columns: 2
                columnSpacing: Theme.space2
                rowSpacing: Theme.space2
                verticalItemAlignment: Grid.AlignVCenter

                Text {
                    width: 160
                    text: "Audio mode"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                }

                ComboBox {
                    id: modeBox

                    width: 224
                    model: ["sub", "dub"]
                    currentIndex: model.indexOf(library.mode)
                    activeFocusOnTab: true
                    onActivated: library.mode = currentText

                    FocusFrame {
                        active: modeBox.activeFocus
                    }
                }

                Text {
                    width: 160
                    text: "Quality"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                }

                ComboBox {
                    id: qualityBox

                    width: 224
                    model: ["best", "1080p", "720p", "480p", "worst"]
                    currentIndex: model.indexOf(library.quality)
                    activeFocusOnTab: true
                    onActivated: library.quality = currentText

                    FocusFrame {
                        active: qualityBox.activeFocus
                    }
                }

                Text {
                    width: 160
                    text: "Skip intro"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                }

                Switch {
                    id: skipSwitch

                    checked: library.skipIntro
                    activeFocusOnTab: true
                    onToggled: library.skipIntro = checked

                    FocusFrame {
                        active: skipSwitch.activeFocus
                    }
                }
            }

            Button {
                id: closeSettingsButton

                text: "Close"
                highlighted: true
                activeFocusOnTab: true
                onClicked: settingsPopup.close()
                Keys.onReturnPressed: closeSettingsButton.clicked()

                FocusFrame {
                    active: closeSettingsButton.activeFocus
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.BackButton
        onClicked: window.goBack()
    }
}
