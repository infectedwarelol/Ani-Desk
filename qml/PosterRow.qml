import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: row

    property string title: ""
    property var items: []
    property bool showProgress: false

    signal showActivated(var show)

    implicitHeight: rowTitle.implicitHeight + Theme.cardSpacing + listView.height

    function scrollBy(distance) {
        const lowestX = listView.originX
        const highestX = Math.max(lowestX, listView.originX + listView.contentWidth - listView.width)
        scrollAnimation.stop()
        scrollAnimation.from = listView.contentX
        scrollAnimation.to = Math.max(lowestX, Math.min(highestX, listView.contentX + distance))
        scrollAnimation.restart()
    }

    Text {
        id: rowTitle

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        text: row.title
        color: Theme.primaryText
        font.pixelSize: 22
        font.bold: true
    }

    NumberAnimation {
        id: scrollAnimation

        target: listView
        property: "contentX"
        duration: Theme.animationDuration * 2
        easing.type: Easing.OutCubic
    }

    ListView {
        id: listView

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: rowTitle.bottom
        anchors.topMargin: Theme.cardSpacing
        height: Theme.cardHeight + 84
        orientation: ListView.Horizontal
        spacing: Theme.cardSpacing
        leftMargin: Theme.pageMargin
        rightMargin: Theme.pageMargin
        clip: true
        focus: true
        currentIndex: 0
        model: row.items
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: Theme.pageMargin
        preferredHighlightEnd: width - Theme.pageMargin
        highlightMoveDuration: 220

        delegate: PosterCard {
            required property var modelData

            y: 14
            show: modelData
            showProgress: row.showProgress
            progress: modelData.progress !== undefined ? modelData.progress : 0
            focus: ListView.isCurrentItem
            onActivated: function (activatedShow) {
                row.showActivated(activatedShow)
            }
        }
    }

    HoverHandler {
        id: rowHover
    }

    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: function (event) {
            const delta = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x
            row.scrollBy(-delta)
        }
    }

    Button {
        id: previousButton

        anchors.left: parent.left
        anchors.verticalCenter: listView.verticalCenter
        width: 48
        height: Theme.cardHeight
        z: 5
        opacity: rowHover.hovered || previousButton.activeFocus ? 1 : 0
        text: "<"
        activeFocusOnTab: true
        onClicked: row.scrollBy(-Theme.cardWidth * 2)
        Keys.onReturnPressed: previousButton.clicked()

        FocusFrame {
            active: previousButton.activeFocus
        }
    }

    Button {
        id: nextButton

        anchors.right: parent.right
        anchors.verticalCenter: listView.verticalCenter
        width: 48
        height: Theme.cardHeight
        z: 5
        opacity: rowHover.hovered || nextButton.activeFocus ? 1 : 0
        text: ">"
        activeFocusOnTab: true
        onClicked: row.scrollBy(Theme.cardWidth * 2)
        Keys.onReturnPressed: nextButton.clicked()

        FocusFrame {
            active: nextButton.activeFocus
        }
    }
}
