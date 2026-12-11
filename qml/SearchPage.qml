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

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    Button {
        id: backButton

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: Theme.space3
        text: "← Back"
        activeFocusOnTab: true
        onClicked: Window.window.goBack()
        Keys.onReturnPressed: backButton.clicked()

        FocusFrame {
            active: backButton.activeFocus
        }
    }

    Text {
        id: heading

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: backButton.bottom
        anchors.topMargin: Theme.space3
        text: "Search"
        color: Theme.primaryText
        font.pixelSize: Theme.fontHeading
        font.weight: Theme.weightStrong
    }

    Row {
        id: searchRow

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: heading.bottom
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        anchors.topMargin: Theme.space2
        spacing: Theme.space2

        TextField {
            id: queryField

            width: searchRow.width - searchButton.width - searchRow.spacing
            height: Theme.controlHeight
            focus: true
            activeFocusOnTab: true
            placeholderText: "Search anime"
            color: Theme.primaryText
            font.pixelSize: Theme.fontBody
            leftPadding: Theme.space2
            rightPadding: Theme.space2
            selectByMouse: true
            onAccepted: searchPage.runSearch()
            Keys.onDownPressed: function (event) {
                searchPage.enterGrid()
                event.accepted = true
            }

            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius

                FocusFrame {
                    active: queryField.activeFocus
                }
            }
        }

        Button {
            id: searchButton

            text: "Search"
            height: Theme.controlHeight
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
        anchors.topMargin: Theme.space2
        color: Theme.muted
        font.pixelSize: Theme.fontLabel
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
        anchors.topMargin: Theme.space2
        leftMargin: Theme.pageMargin
        rightMargin: Theme.pageMargin
        topMargin: Theme.space1
        bottomMargin: Theme.space3
        cellWidth: Theme.cardWidth + Theme.space2
        cellHeight: Theme.cardFootprintHeight + Theme.space3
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
