import QtQuick
import QtQuick.Controls
import QtQuick.Window

ApplicationWindow {
    id: window

    width: 1280
    height: 800 + Theme.space4
    minimumWidth: 960
    minimumHeight: 600
    visible: true
    title: "Ani-Desk"
    color: Theme.background
    flags: Qt.Window | Qt.FramelessWindowHint

    readonly property int resizeBorder: Theme.space1

    header: WindowControls {
        id: windowControls

        targetWindow: window
    }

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
    readonly property Component myListPage: Component { MyListPage {} }
    readonly property Component detailPage: Component { DetailPage {} }
    readonly property Component dependencyPage: Component { DependencyPage {} }

    readonly property var navEntries: [
        { label: "Home", pageName: "homePage" },
        { label: "Search", pageName: "searchPage" },
        { label: "My list", pageName: "myListPage" },
        { label: "Settings", pageName: "" }
    ]
    readonly property var currentPage: stack.currentItem
    readonly property bool navVisible: currentPageName() !== "dependencyPage" || dependencies.ready
    readonly property bool navTransparent: currentPageName() === "homePage" && currentPage.scrolled !== true

    function currentPageName() {
        return stack.currentItem ? stack.currentItem.objectName : ""
    }

    function pageComponent(pageName) {
        switch (pageName) {
        case "homePage":
            return window.homePage
        case "searchPage":
            return window.searchPage
        case "myListPage":
            return window.myListPage
        default:
            return null
        }
    }

    function navEntryIndex(pageName) {
        for (let index = 0; index < navEntries.length; ++index) {
            if (pageName !== "" && navEntries[index].pageName === pageName)
                return index
        }
        return 0
    }

    function navigateTo(pageName) {
        if (currentPageName() === pageName)
            return
        stack.clear(StackView.Immediate)
        if (pageName !== "homePage")
            stack.push(window.homePage, {}, StackView.Immediate)
        stack.push(pageComponent(pageName), {}, StackView.Immediate)
    }

    function focusNav() {
        navRepeater.itemAt(navEntryIndex(currentPageName())).forceActiveFocus()
    }

    function focusPage() {
        const page = stack.currentItem
        if (page && page.focusContent !== undefined)
            page.focusContent()
    }

    function keyHints() {
        switch (currentPageName()) {
        case "homePage":
            return ["A/Enter Select", "B/Esc Back", "Y or / Search", "X/F My list", "Start/Menu Settings"]
        case "searchPage":
            return ["A/Enter Select", "B/Esc Back", "Y or / Search", "Start/Menu Settings"]
        case "myListPage":
            return ["A/Enter Open", "X/F Remove", "B/Esc Back", "Start/Menu Settings"]
        default:
            return ["A/Enter Select", "B/Esc Back"]
        }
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

    function restoreFocusAfterToast() {
        if (window.activeFocusItem === null) {
            window.focusPage()
        }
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
            const withControl = (event.modifiers & Qt.ControlModifier) !== 0
            if (event.key === Qt.Key_Slash || (event.key === Qt.Key_F && withControl)) {
                window.showSearch()
                event.accepted = true
            } else if (event.key === Qt.Key_F && !event.isAutoRepeat && window.navVisible && window.currentPageName() !== "myListPage") {
                window.navigateTo("myListPage")
                event.accepted = true
            }
        }
    }

    Shortcut {
        sequence: "F11"
        onActivated: windowControls.toggleFullScreen()
    }

    Item {
        parent: window.Overlay.overlay
        anchors.fill: parent
        z: 40

        Repeater {
            model: [
                { edges: Qt.LeftEdge, cursor: Qt.SizeHorCursor },
                { edges: Qt.RightEdge, cursor: Qt.SizeHorCursor },
                { edges: Qt.TopEdge, cursor: Qt.SizeVerCursor },
                { edges: Qt.BottomEdge, cursor: Qt.SizeVerCursor },
                { edges: Qt.LeftEdge | Qt.TopEdge, cursor: Qt.SizeFDiagCursor },
                { edges: Qt.RightEdge | Qt.BottomEdge, cursor: Qt.SizeFDiagCursor },
                { edges: Qt.RightEdge | Qt.TopEdge, cursor: Qt.SizeBDiagCursor },
                { edges: Qt.LeftEdge | Qt.BottomEdge, cursor: Qt.SizeBDiagCursor }
            ]

            delegate: Item {
                id: resizeHandle

                required property var modelData

                readonly property bool onLeft: (modelData.edges & Qt.LeftEdge) !== 0
                readonly property bool onRight: (modelData.edges & Qt.RightEdge) !== 0
                readonly property bool onTop: (modelData.edges & Qt.TopEdge) !== 0
                readonly property bool onBottom: (modelData.edges & Qt.BottomEdge) !== 0
                readonly property bool horizontalOnly: !onTop && !onBottom
                readonly property bool verticalOnly: !onLeft && !onRight
                readonly property int cornerSize: window.resizeBorder * 2

                visible: window.visibility === Window.Windowed
                x: onRight ? window.width - width : 0
                y: onBottom ? window.height - height : 0
                width: verticalOnly ? window.width : (horizontalOnly ? window.resizeBorder : cornerSize)
                height: horizontalOnly ? window.height : (verticalOnly ? window.resizeBorder : cornerSize)

                HoverHandler {
                    cursorShape: resizeHandle.modelData.cursor
                }

                DragHandler {
                    target: null
                    onActiveChanged: {
                        if (active) {
                            window.startSystemResize(resizeHandle.modelData.edges)
                        }
                    }
                }
            }
        }
    }

    Item {
        id: navBar

        z: 20
        visible: window.navVisible
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Theme.navHeight

        Rectangle {
            anchors.fill: parent
            color: window.navTransparent ? "transparent" : Theme.background
        }

        Row {
            anchors.left: parent.left
            anchors.leftMargin: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.space4

            Repeater {
                id: navRepeater

                model: window.navEntries

                delegate: Item {
                    id: navItem

                    required property var modelData
                    required property int index

                    readonly property bool current: modelData.pageName !== "" && window.currentPageName() === modelData.pageName

                    function activate() {
                        if (modelData.pageName === "") {
                            window.openSettings()
                        } else {
                            window.navigateTo(modelData.pageName)
                        }
                    }

                    width: navLabel.implicitWidth + 2 * Theme.space2
                    height: Theme.navHeight
                    activeFocusOnTab: true

                    Keys.onPressed: function (event) {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                            navItem.activate()
                        } else if (event.key === Qt.Key_Down) {
                            window.focusPage()
                        } else if (event.key === Qt.Key_Left) {
                            navRepeater.itemAt(Math.max(0, navItem.index - 1)).forceActiveFocus()
                        } else if (event.key === Qt.Key_Right) {
                            navRepeater.itemAt(Math.min(navRepeater.count - 1, navItem.index + 1)).forceActiveFocus()
                        } else {
                            return
                        }
                        event.accepted = true
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: navItem.activate()
                    }

                    Text {
                        id: navLabel

                        anchors.centerIn: parent
                        text: navItem.modelData.label
                        color: navItem.activeFocus || navItem.current ? Theme.primaryText : Theme.muted
                        font.pixelSize: Theme.fontLabel
                        font.weight: Theme.weightStrong
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: Theme.focusWidth
                        color: Theme.accent
                        visible: navItem.current
                    }

                    FocusFrame {
                        active: navItem.activeFocus
                    }
                }
            }
        }
    }

    Rectangle {
        id: keyHintBar

        z: 6
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: keyHintStrip.implicitWidth + 2 * Theme.space2
        height: Theme.chipHeight + 2 * Theme.space1
        color: Theme.background

        Row {
            id: keyHintStrip

            anchors.centerIn: parent
            spacing: Theme.space1

            Repeater {
                model: window.keyHints()

                delegate: Rectangle {
                    required property string modelData

                    width: hintText.implicitWidth + 2 * Theme.space1
                    height: Theme.chipHeight
                    radius: Theme.radius
                    color: Theme.surface

                    Text {
                        id: hintText

                        anchors.centerIn: parent
                        text: parent.modelData
                        color: Theme.muted
                        font.pixelSize: Theme.fontCaption
                    }
                }
            }
        }
    }

    Rectangle {
        id: busyToast

        z: 90
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.space3
        anchors.bottomMargin: Theme.space3
        width: toastText.implicitWidth + cancelToastButton.implicitWidth + 3 * Theme.space2
        height: Theme.controlHeight
        radius: Theme.radius
        color: Theme.surfaceRaised
        visible: library.busy && !library.playing

        onVisibleChanged: {
            if (visible) {
                cancelToastButton.forceActiveFocus()
            } else {
                Qt.callLater(window.restoreFocusAfterToast)
            }
        }

        Text {
            id: toastText

            anchors.left: parent.left
            anchors.leftMargin: Theme.space2
            anchors.verticalCenter: parent.verticalCenter
            text: library.busyMessage
            color: Theme.primaryText
            font.pixelSize: Theme.fontLabel
        }

        Button {
            id: cancelToastButton

            anchors.left: toastText.right
            anchors.leftMargin: Theme.space2
            anchors.verticalCenter: parent.verticalCenter
            text: "Cancel"
            activeFocusOnTab: true
            onClicked: library.cancel()
            Keys.onReturnPressed: cancelToastButton.clicked()

            FocusFrame {
                active: cancelToastButton.activeFocus
            }
        }
    }

    Rectangle {
        id: busyOverlay

        anchors.fill: parent
        color: Theme.scrim
        visible: library.busy && library.playing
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

                Text {
                    width: 160
                    text: "Subtitle timing"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                }

                SpinBox {
                    id: subtitleDelayBox

                    width: 224
                    from: -100
                    to: 100
                    stepSize: 1
                    editable: false
                    value: Math.round(library.subtitleDelay * 10)
                    activeFocusOnTab: true
                    textFromValue: function (tenths) {
                        if (tenths === 0) {
                            return "In sync"
                        }
                        const seconds = Math.abs(tenths / 10).toFixed(1) + " s"
                        return tenths < 0 ? seconds + " earlier" : seconds + " later"
                    }
                    onValueModified: library.subtitleDelay = value / 10

                    FocusFrame {
                        active: subtitleDelayBox.activeFocus
                    }
                }

                Text {
                    width: 160
                    text: "Discord status"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                }

                Switch {
                    id: discordSwitch

                    checked: library.discordPresence
                    activeFocusOnTab: true
                    onToggled: library.discordPresence = checked

                    FocusFrame {
                        active: discordSwitch.activeFocus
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
