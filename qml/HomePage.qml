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
    readonly property var localRowKeys: ["continueWatching", "favorites", "history"]
    readonly property bool scrolled: rowList.headerItem !== null && rowList.contentY - rowList.headerItem.y > Theme.space2
    readonly property var heroBanner: rowList.headerItem
    readonly property bool homeFailed: {
        const rows = library.homeRows || []
        const remoteRows = rows.filter(row => home.localRowKeys.indexOf(row.key) < 0)
        return library.trending.length === 0
            && remoteRows.length > 0
            && remoteRows.every(row => row.loaded === true && (row.items || []).length === 0)
    }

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

    function focusContent() {
        if (heroBanner.hasShow || heroBanner.failed)
            heroBanner.focusPrimary()
        else
            home.selectRow(0)
    }

    function isRowHidden(row) {
        return row.loaded === true && (row.items || []).length === 0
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
        if (rowList.currentIndex === 0) {
            rowList.positionViewAtBeginning()
        } else {
            rowList.positionViewAtIndex(rowList.currentIndex, ListView.Contain)
        }
        const visibleTop = rowList.currentItem.y - Theme.navHeight - Theme.space2
        if (visibleTop < rowList.contentY)
            rowList.contentY = Math.max(rowList.originY, visibleTop)
        rowList.currentItem.forceActiveFocus()
    }

    function handleNavigationKey(key) {
        switch (key) {
        case Qt.Key_Up:
            if (rowList.currentIndex > 0) {
                selectRow(rowList.currentIndex - 1)
            } else {
                rowList.positionViewAtBeginning()
                if (heroBanner.hasShow || heroBanner.failed)
                    heroBanner.focusPrimary()
                else
                    Window.window.focusNav()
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
            failed: home.homeFailed
            onPlayRequested: function (selectedShow) {
                home.openDetail(selectedShow, true)
            }
            onDetailsRequested: function (selectedShow) {
                home.openDetail(selectedShow, false)
            }
            onDownRequested: home.selectRow(0)
            onUpRequested: Window.window.focusNav()
            onRetryRequested: library.refreshHome()
        }

        delegate: PosterRow {
            required property string key

            property var rowState: library.homeRow(key)

            Connections {
                target: library

                function onHomeRowChanged(changedKey) {
                    if (changedKey === key)
                        rowState = library.homeRow(key)
                }
            }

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
}
