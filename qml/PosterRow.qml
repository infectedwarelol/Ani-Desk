import QtQuick
import QtQuick.Controls

FocusScope {
    id: row

    property string title: ""
    property var items: []
    property bool showProgress: false
    property bool loaded: false
    property bool loading: false

    readonly property bool showSkeleton: !loaded || loading
    readonly property int skeletonCount: 7

    signal showActivated(var show)

    implicitHeight: rowTitle.implicitHeight + Theme.space2 + listView.height

    readonly property real arrowScrollDistance: Theme.cardWidth * 2
    readonly property int wheelNotch: 120
    property real pendingWheelDelta: 0

    function scrollByWheel(delta) {
        pendingWheelDelta += delta
        const notches = pendingWheelDelta > 0 ? Math.floor(pendingWheelDelta / wheelNotch) : Math.ceil(pendingWheelDelta / wheelNotch)
        if (notches === 0) {
            return
        }
        pendingWheelDelta -= notches * wheelNotch
        const runningTarget = scrollAnimation.running ? scrollAnimation.to : listView.contentX
        scrollFrom(runningTarget, -notches * arrowScrollDistance)
    }

    function scrollFrom(startX, distance) {
        const lowestX = listView.originX
        const highestX = Math.max(lowestX, listView.originX + listView.contentWidth - listView.width)
        scrollAnimation.stop()
        scrollAnimation.from = listView.contentX
        scrollAnimation.to = Math.max(lowestX, Math.min(highestX, startX + distance))
        scrollAnimation.restart()
    }

    function scrollBy(distance) {
        scrollFrom(listView.contentX, distance)
    }

    Text {
        id: rowTitle

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        text: row.title
        color: Theme.primaryText
        font.pixelSize: Theme.fontTitle
        font.weight: Theme.weightStrong
    }

    NumberAnimation {
        id: scrollAnimation

        target: listView
        property: "contentX"
        duration: Theme.durationNormal
        easing.type: Easing.OutCubic
    }

    Row {
        id: skeletonRow

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: listView.top
        anchors.topMargin: Theme.space1
        spacing: Theme.cardSpacing
        visible: row.showSkeleton

        Repeater {
            model: row.skeletonCount

            Rectangle {
                width: Theme.cardWidth
                height: Theme.cardHeight
                radius: Theme.radius
                color: Theme.surface
            }
        }
    }

    ListView {
        id: listView

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: rowTitle.bottom
        anchors.topMargin: Theme.space2
        height: Theme.cardFootprintHeight + 2 * Theme.space1
        orientation: ListView.Horizontal
        spacing: Theme.cardSpacing
        leftMargin: Theme.pageMargin
        rightMargin: 0
        clip: true
        focus: true
        visible: !row.showSkeleton
        interactive: false
        boundsBehavior: Flickable.StopAtBounds
        currentIndex: 0
        model: row.items
        highlightFollowsCurrentItem: true
        highlightRangeMode: ListView.ApplyRange
        preferredHighlightBegin: Theme.pageMargin
        preferredHighlightEnd: width - Theme.pageMargin
        highlightMoveDuration: Theme.durationNormal

        WheelHandler {
            orientation: Qt.Horizontal
            blocking: false
            target: null
            onWheel: function (event) {
                row.scrollByWheel(event.angleDelta.x)
            }
        }

        WheelHandler {
            orientation: Qt.Vertical
            acceptedModifiers: Qt.ShiftModifier
            target: null
            onWheel: function (event) {
                row.scrollByWheel(event.angleDelta.y)
            }
        }

        delegate: PosterCard {
            required property var modelData

            y: Theme.space1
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

    Button {
        id: previousButton

        anchors.left: parent.left
        anchors.verticalCenter: listView.verticalCenter
        width: Theme.space6
        height: Theme.cardHeight
        z: 5
        opacity: rowHover.hovered || previousButton.activeFocus ? 1 : 0
        text: "‹"
        activeFocusOnTab: true
        onClicked: row.scrollBy(-row.arrowScrollDistance)
        Keys.onReturnPressed: previousButton.clicked()

        FocusFrame {
            active: previousButton.activeFocus
        }
    }

    Button {
        id: nextButton

        anchors.right: parent.right
        anchors.verticalCenter: listView.verticalCenter
        width: Theme.space6
        height: Theme.cardHeight
        z: 5
        opacity: rowHover.hovered || nextButton.activeFocus ? 1 : 0
        text: "›"
        activeFocusOnTab: true
        onClicked: row.scrollBy(row.arrowScrollDistance)
        Keys.onReturnPressed: nextButton.clicked()

        FocusFrame {
            active: nextButton.activeFocus
        }
    }
}
