import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: home

    objectName: "homePage"
    focus: true

    readonly property var heroShows: library.trending.slice(0, Theme.heroSlideCount)
    readonly property int rowPageJump: 3
    readonly property int rowCacheBuffer: Theme.cardFootprintHeight + Theme.space5 + Theme.space3 + Theme.space2

    Component.onCompleted: {
        if (library.trending.length === 0)
            library.refreshHome()
        syncRowKeys()
    }

    ListModel {
        id: rowKeysModel
    }

    Connections {
        target: library.homeRows !== undefined ? library : null

        function onHomeRowsChanged() {
            home.syncRowKeys()
        }
    }

    function isRowHidden(row) {
        return row.loaded === true && (row.items || []).length === 0
    }

    function findRow(key) {
        const rows = library.homeRows || []
        for (let index = 0; index < rows.length; ++index) {
            if (rows[index].key === key)
                return rows[index]
        }
        return {}
    }

    function truncateRowKeysFrom(start) {
        if (rowKeysModel.count > start)
            rowKeysModel.remove(start, rowKeysModel.count - start)
    }

    function syncRowKeys() {
        const rows = library.homeRows || []
        const keys = rows.filter(row => !home.isRowHidden(row)).map(row => row.key)
        for (let index = 0; index < keys.length; ++index) {
            if (index < rowKeysModel.count && rowKeysModel.get(index).key === keys[index])
                continue
            truncateRowKeysFrom(index)
            rowKeysModel.append({ key: keys[index] })
        }
        truncateRowKeysFrom(keys.length)
    }

    function openDetail(selectedShow, autoPlay) {
        Window.window.showDetail(selectedShow, autoPlay)
    }

    function selectRow(index) {
        if (rowKeysModel.count === 0) {
            return
        }
        rowList.currentIndex = Math.max(0, Math.min(rowKeysModel.count - 1, index))
        rowList.positionViewAtIndex(rowList.currentIndex, ListView.Contain)
        rowList.currentItem.forceActiveFocus()
    }

    function handleNavigationKey(key) {
        switch (key) {
        case Qt.Key_Up:
            if (rowList.currentIndex > 0) {
                selectRow(rowList.currentIndex - 1)
            } else if (rowList.headerItem) {
                rowList.positionViewAtBeginning()
                rowList.headerItem.focusPrimary()
            }
            return true
        case Qt.Key_Down:
            selectRow(rowList.currentIndex + 1)
            return true
        case Qt.Key_PageUp:
            selectRow(rowList.currentIndex - rowPageJump)
            return true
        case Qt.Key_PageDown:
            selectRow(rowList.currentIndex + rowPageJump)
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
        model: rowKeysModel
        keyNavigationEnabled: false
        clip: true
        spacing: Theme.space5
        currentIndex: 0
        cacheBuffer: home.rowCacheBuffer
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: false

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
            required property string key

            readonly property var rowState: home.findRow(key)

            Component.onCompleted: {
                if (library.loadHomeRow !== undefined)
                    library.loadHomeRow(key)
            }

            width: rowList.width
            title: rowState.title || ""
            items: rowState.items || []
            loaded: rowState.loaded === true
            loading: rowState.loading === true
            showProgress: rowState.kind === "progress"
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
