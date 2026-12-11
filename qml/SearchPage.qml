import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: searchPage

    objectName: "searchPage"
    focus: true

    property var results: []
    property string lastQuery: ""
    property bool gridActive: false
    readonly property int columnCount: Math.max(1, Math.floor(resultsGrid.width / resultsGrid.cellWidth))

    function runSearch() {
        const query = queryField.text.trim()
        if (query.length === 0) {
            return
        }
        lastQuery = query
        library.search(query)
    }

    function enterGrid() {
        if (resultsGrid.count > 0) {
            gridActive = true
        }
    }

    Connections {
        target: library

        function onSearchFinished(shows) {
            searchPage.results = shows
            searchPage.gridActive = false
            resultsGrid.currentIndex = 0
        }
    }

    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Escape || event.key === Qt.Key_Backspace) {
            Window.window.goBack()
            event.accepted = true
        }
    }

    Keys.onUpPressed: function (event) {
        if (gridActive && resultsGrid.currentIndex < columnCount) {
            gridActive = false
            queryField.forceActiveFocus()
            event.accepted = true
        }
    }

    Text {
        id: heading

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: 32
        text: "Search"
        color: Theme.primaryText
        font.pixelSize: 30
        font.bold: true
    }

    Row {
        id: searchRow

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: heading.bottom
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        anchors.topMargin: 20
        spacing: 12

        TextField {
            id: queryField

            width: searchRow.width - searchButton.width - searchRow.spacing
            height: 48
            focus: true
            activeFocusOnTab: true
            placeholderText: "Search anime"
            color: Theme.primaryText
            font.pixelSize: 18
            leftPadding: 16
            rightPadding: 16
            selectByMouse: true
            onAccepted: searchPage.runSearch()
            Keys.onDownPressed: function (event) {
                searchPage.enterGrid()
                event.accepted = true
            }

            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius
                border.width: Theme.focusWidth
                border.color: queryField.activeFocus ? Theme.accent : "transparent"
            }
        }

        Button {
            id: searchButton

            text: "Search"
            height: 48
            highlighted: true
            activeFocusOnTab: true
            onClicked: searchPage.runSearch()
            Keys.onReturnPressed: searchButton.clicked()

            FocusFrame {
                active: searchButton.activeFocus
            }
        }
    }

    Text {
        id: statusLabel

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: searchRow.bottom
        anchors.topMargin: 14
        color: Theme.muted
        font.pixelSize: 15
        text: searchPage.lastQuery.length === 0 ? "" : (searchPage.results.length > 0
            ? searchPage.results.length + " results for '" + searchPage.lastQuery + "'"
            : "No results for '" + searchPage.lastQuery + "'")
    }

    GridView {
        id: resultsGrid

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: statusLabel.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.pageMargin - 14
        anchors.rightMargin: Theme.pageMargin - 14
        anchors.topMargin: 12
        anchors.bottomMargin: 24
        cellWidth: Theme.cardWidth + 28
        cellHeight: Theme.cardHeight + 84
        clip: true
        model: searchPage.results
        keyNavigationWraps: false
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true

        delegate: PosterCard {
            required property var modelData

            show: modelData
            focus: GridView.isCurrentItem && searchPage.gridActive
            onActivated: function (selectedShow) {
                Window.window.showDetail(selectedShow, false)
            }
        }
    }
}
