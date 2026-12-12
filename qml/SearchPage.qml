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
    property bool searching: false
    property bool showingSuggestions: true
    property string suggestionText: ""
    property bool newestFirst: false
    readonly property int columnCount: Math.max(1, Math.floor(resultsGrid.width / resultsGrid.cellWidth))
    readonly property bool scrolled: resultsGrid.contentY - resultsGrid.originY > 0
    readonly property bool showEmptyHint: !searching && !showingSuggestions && lastQuery.length > 0 && results.length === 0
    readonly property int suggestionDelayMilliseconds: 300

    Component.onCompleted: library.suggest("")

    function focusContent() {
        queryField.forceActiveFocus()
    }

    function runSearch() {
        const query = queryField.text.trim()
        if (query.length === 0) {
            return
        }
        suggestionTimer.stop()
        lastQuery = query
        showingSuggestions = false
        searching = true
        library.search(query)
    }

    function enterGrid() {
        if (resultsGrid.count > 0) {
            gridActive = true
            resultsGrid.forceActiveFocus()
        }
    }

    Timer {
        id: suggestionTimer

        interval: searchPage.suggestionDelayMilliseconds
        onTriggered: library.suggest(queryField.text, searchPage.newestFirst)
    }

    Connections {
        target: library

        function onSuggestionsReady(text, shows) {
            if (!searchPage.showingSuggestions || text !== queryField.text.trim()) {
                return
            }
            if (shows.length === 0 && text.length > 0 && searchPage.results.length > 0 && searchPage.suggestionText.length > 0) {
                return
            }
            searchPage.suggestionText = text
            searchPage.results = shows
            searchPage.gridActive = false
            resultsGrid.currentIndex = 0
        }

        function onSearchFinished(shows) {
            searchPage.searching = false
            searchPage.results = shows
            searchPage.gridActive = false
            resultsGrid.currentIndex = 0
        }

        function onBackendFailed() {
            searchPage.searching = false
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

    Text {
        id: heading

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: Theme.navHeight + Theme.space2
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

            width: searchRow.width - searchButton.width - sortButton.width - searchRow.spacing * 2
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
            onTextEdited: {
                searchPage.showingSuggestions = true
                suggestionTimer.restart()
            }
            Keys.onDownPressed: function (event) {
                searchPage.enterGrid()
                event.accepted = true
            }
            Keys.onUpPressed: function (event) {
                Window.window.focusNav()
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
            id: sortButton

            text: searchPage.newestFirst ? "Newest first" : "Best match"
            height: Theme.controlHeight
            checkable: true
            checked: searchPage.newestFirst
            activeFocusOnTab: true
            Accessible.name: "Sort results: " + text
            onToggled: {
                searchPage.newestFirst = checked
                searchPage.showingSuggestions = true
                library.suggest(queryField.text, searchPage.newestFirst)
            }
            Keys.onReturnPressed: sortButton.toggle()

            FocusFrame {
                active: sortButton.activeFocus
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

    Column {
        id: statusColumn

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: searchRow.bottom
        anchors.topMargin: Theme.space2
        spacing: Theme.space1

        Text {
            color: Theme.muted
            font.pixelSize: Theme.fontLabel
            text: searchPage.showingSuggestions
                ? (searchPage.suggestionText.length === 0
                    ? "Trending now"
                    : (searchPage.results.length > 0
                        ? "Top matches for “" + searchPage.suggestionText + "” · Enter for all sources"
                        : "No matches for “" + searchPage.suggestionText + "”"))
                : searchPage.searching
                ? "Searching for “" + searchPage.lastQuery + "”"
                : (searchPage.lastQuery.length === 0 ? ""
                    : (searchPage.results.length > 0
                        ? searchPage.results.length + " results for “" + searchPage.lastQuery + "”"
                        : "No results for “" + searchPage.lastQuery + "”"))
        }

        Text {
            visible: searchPage.showEmptyHint
            color: Theme.muted
            font.pixelSize: Theme.fontLabel
            text: "Check the spelling or try a different title."
        }
    }

    Flow {
        id: skeletonFlow

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: statusColumn.bottom
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        anchors.topMargin: Theme.space2
        spacing: Theme.space2
        visible: searchPage.searching
        clip: true

        Repeater {
            model: 12

            Rectangle {
                width: Theme.cardWidth
                height: Theme.cardHeight
                radius: Theme.radius
                color: Theme.surface
            }
        }
    }

    GridView {
        id: resultsGrid

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: statusColumn.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: Theme.space2
        leftMargin: Theme.pageMargin
        rightMargin: Theme.pageMargin
        topMargin: Theme.space1
        bottomMargin: Theme.space3
        cellWidth: Theme.cardWidth + Theme.space2
        cellHeight: Theme.cardFootprintHeight + Theme.space3
        clip: true
        visible: !searchPage.searching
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
