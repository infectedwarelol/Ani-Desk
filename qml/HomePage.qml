import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: home

    objectName: "homePage"
    focus: true

    Component.onCompleted: {
        if (library.trending.length === 0)
            library.refreshHome()
    }

    readonly property var heroShows: library.trending.slice(0, Theme.heroSlideCount)
    readonly property var rowDefinitions: [
        { title: "Continue watching", items: library.continueWatching, showProgress: true },
        { title: "My list", items: library.favorites, showProgress: false },
        { title: "Trending now", items: library.trending, showProgress: false },
        { title: "Popular this season", items: library.popular, showProgress: false },
        { title: "Recently watched", items: library.history, showProgress: false }
    ].filter(definition => definition.items.length > 0)

    function openDetail(selectedShow, autoPlay) {
        Window.window.showDetail(selectedShow, autoPlay)
    }

    function selectRow(index) {
        if (rowList.count === 0) {
            return
        }
        rowList.currentIndex = Math.max(0, Math.min(rowList.count - 1, index))
        rowList.currentItem.forceActiveFocus()
    }

    function handleNavigationKey(key) {
        switch (key) {
        case Qt.Key_Up:
            if (rowList.currentIndex > 0) {
                selectRow(rowList.currentIndex - 1)
            } else if (rowList.headerItem) {
                rowList.headerItem.focusPrimary()
            }
            return true
        case Qt.Key_Down:
            selectRow(rowList.currentIndex + 1)
            return true
        case Qt.Key_PageUp:
            selectRow(rowList.currentIndex - 3)
            return true
        case Qt.Key_PageDown:
            selectRow(rowList.currentIndex + 3)
            return true
        case Qt.Key_Escape:
        case Qt.Key_Backspace:
            Window.window.goBack()
            return true
        default:
            return false
        }
    }

    Keys.onPressed: function (event) {
        event.accepted = handleNavigationKey(event.key)
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    ListView {
        id: rowList

        anchors.fill: parent
        model: home.rowDefinitions
        keyNavigationEnabled: false
        clip: true
        spacing: Theme.space5
        currentIndex: 0
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: height * 0.25
        preferredHighlightEnd: height * 0.75
        highlightMoveDuration: Theme.durationNormal

        header: HeroBanner {
            width: rowList.width
            shows: home.heroShows
            onPlayRequested: function (selectedShow) {
                home.openDetail(selectedShow, true)
            }
            onDetailsRequested: function (selectedShow) {
                home.openDetail(selectedShow, false)
            }
            onDownRequested: home.selectRow(0)
        }

        delegate: PosterRow {
            required property var modelData

            width: rowList.width
            title: modelData.title
            items: modelData.items
            showProgress: modelData.showProgress
            focus: ListView.isCurrentItem
            onShowActivated: function (selectedShow) {
                home.openDetail(selectedShow, false)
            }
        }
    }

    Item {
        id: topBar

        z: 5
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        anchors.topMargin: Theme.space3
        height: Theme.space6

        Keys.onDownPressed: function (event) {
            home.selectRow(0)
            event.accepted = true
        }

        Row {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: "Ani"
                color: Theme.accent
                font.pixelSize: Theme.fontHeading
                font.weight: Theme.weightStrong
            }

            Text {
                text: "-Desk"
                color: Theme.primaryText
                font.pixelSize: Theme.fontHeading
                font.weight: Theme.weightStrong
            }
        }

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.space2

            Button {
                id: searchButton

                text: "Search"
                activeFocusOnTab: true
                onClicked: Window.window.showSearch()
                Keys.onReturnPressed: searchButton.clicked()

                FocusFrame {
                    active: searchButton.activeFocus
                }
            }

            Button {
                id: settingsButton

                text: "Settings"
                activeFocusOnTab: true
                onClicked: Window.window.openSettings()
                Keys.onReturnPressed: settingsButton.clicked()

                FocusFrame {
                    active: settingsButton.activeFocus
                }
            }
        }
    }
}
