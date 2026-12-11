import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: page

    objectName: "myListPage"
    focus: true

    readonly property bool isEmpty: library.favorites.length === 0
    readonly property bool scrolled: favoriteGrid.contentY - favoriteGrid.originY > 0
    readonly property int columnCount: Math.max(1, Math.floor(favoriteGrid.width / favoriteGrid.cellWidth))

    function focusContent() {
        if (page.isEmpty)
            browseButton.forceActiveFocus()
        else
            favoriteGrid.forceActiveFocus()
    }

    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Escape || event.key === Qt.Key_Backspace) {
            Window.window.goBack()
            event.accepted = true
        }
    }

    Keys.onUpPressed: function (event) {
        if (page.isEmpty || favoriteGrid.currentIndex < page.columnCount) {
            Window.window.focusNav()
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
        text: "My list"
        color: Theme.primaryText
        font.pixelSize: Theme.fontHeading
        font.weight: Theme.weightStrong
    }

    Text {
        id: countLabel

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: heading.bottom
        anchors.topMargin: Theme.space1
        visible: !page.isEmpty
        text: library.favorites.length + (library.favorites.length === 1 ? " title" : " titles")
        color: Theme.muted
        font.pixelSize: Theme.fontLabel
    }

    GridView {
        id: favoriteGrid

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: countLabel.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: Theme.space2
        leftMargin: Theme.pageMargin
        rightMargin: Theme.pageMargin
        topMargin: Theme.space1
        bottomMargin: Theme.space3
        cellWidth: Theme.cardWidth + Theme.space2
        cellHeight: Theme.cardFootprintHeight + Theme.space3
        clip: true
        focus: true
        visible: !page.isEmpty
        model: library.favorites
        keyNavigationWraps: false
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true

        delegate: PosterCard {
            required property var modelData

            show: modelData
            focus: GridView.isCurrentItem
            onActivated: function (selectedShow) {
                Window.window.showDetail(selectedShow, false)
            }
        }
    }

    Column {
        anchors.centerIn: parent
        width: Theme.cardWidth * 3
        spacing: Theme.space2
        visible: page.isEmpty

        Text {
            width: parent.width
            text: "Your list is empty"
            color: Theme.primaryText
            font.pixelSize: Theme.fontHeading
            font.weight: Theme.weightStrong
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Text {
            width: parent.width
            text: "Press F on any title to add it."
            color: Theme.muted
            font.pixelSize: Theme.fontBody
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item {
            width: parent.width
            height: browseButton.height

            Button {
                id: browseButton

                anchors.horizontalCenter: parent.horizontalCenter
                text: "Browse home"
                highlighted: true
                activeFocusOnTab: true
                onClicked: Window.window.navigateTo("homePage")
                Keys.onReturnPressed: browseButton.clicked()

                FocusFrame {
                    active: browseButton.activeFocus
                }
            }
        }
    }
}
