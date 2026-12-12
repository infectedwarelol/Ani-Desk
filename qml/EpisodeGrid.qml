import QtQuick

FocusScope {
    id: grid

    property var episodes: []
    property var details: []
    property string showTitle: ""
    property bool active: false
    property int progressRevision: 0
    readonly property int minimumCardWidth: 272
    readonly property int usableWidth: Math.max(0, width - Theme.space1)
    readonly property int columns: Math.max(1, Math.floor((usableWidth + Theme.cardSpacing) / (minimumCardWidth + Theme.cardSpacing)))
    readonly property int cardWidth: Math.max(minimumCardWidth, Math.floor(usableWidth / columns) - Theme.cardSpacing)
    readonly property int thumbnailHeight: Math.round(cardWidth * 9 / 16)
    readonly property int labelHeight: 64
    readonly property int cardHeight: thumbnailHeight + Theme.space1 + labelHeight

    signal episodeActivated(string episode)
    signal exitedUp()

    function activate() {
        if (episodes.length === 0) {
            return
        }
        active = true
    }

    function detailAt(position) {
        return position < details.length ? details[position] : null
    }

    Connections {
        target: library

        function onPlaybackFinished() {
            grid.progressRevision += 1
        }
    }

    Text {
        id: heading

        anchors.left: parent.left
        anchors.top: parent.top
        text: "Episodes"
        color: Theme.primaryText
        font.pixelSize: Theme.fontTitle
        font.weight: Theme.weightStrong
    }

    Text {
        anchors.left: parent.left
        anchors.top: heading.bottom
        anchors.topMargin: Theme.space2
        visible: grid.episodes.length === 0
        text: "No episodes loaded yet"
        color: Theme.muted
        font.pixelSize: Theme.fontBody
    }

    GridView {
        id: episodeView

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: heading.bottom
        anchors.topMargin: Theme.space2
        anchors.bottom: parent.bottom
        topMargin: Theme.space1
        leftMargin: Theme.space1
        clip: true
        cellWidth: grid.cardWidth + Theme.cardSpacing
        cellHeight: grid.cardHeight + Theme.cardSpacing
        model: grid.episodes
        keyNavigationWraps: false
        boundsBehavior: Flickable.StopAtBounds
        highlightFollowsCurrentItem: true

        Keys.onUpPressed: function (event) {
            if (episodeView.currentIndex < grid.columns) {
                grid.active = false
                grid.exitedUp()
                event.accepted = true
            }
        }

        delegate: Item {
            id: tile

            required property var modelData
            required property int index

            readonly property var detail: grid.detailAt(index)
            readonly property string thumbnailSource: detail ? Theme.imageSource(detail.thumbnailUrl) : ""
            readonly property string episodeTitle: detail ? detail.title : ""
            readonly property real progress: grid.progressRevision >= 0 ? library.episodeProgress(grid.showTitle, modelData) : 0
            readonly property bool emphasized: activeFocus || pointer.containsMouse

            width: grid.cardWidth
            height: grid.cardHeight
            scale: emphasized ? 1.04 : 1
            transformOrigin: Item.Center
            activeFocusOnTab: true
            focus: GridView.isCurrentItem && grid.active

            Behavior on scale {
                NumberAnimation {
                    duration: Theme.durationFast
                }
            }

            Keys.onPressed: function (event) {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                    grid.episodeActivated(tile.modelData)
                    event.accepted = true
                }
            }

            Rectangle {
                id: thumbnail

                width: parent.width
                height: grid.thumbnailHeight
                radius: Theme.radius
                color: Theme.surface
                clip: true

                Image {
                    id: thumbnailImage

                    anchors.fill: parent
                    source: tile.thumbnailSource
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    visible: status === Image.Ready
                }

                Text {
                    anchors.centerIn: parent
                    visible: !thumbnailImage.visible
                    text: "Episode " + tile.modelData
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Theme.weightStrong
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: Theme.progressHeight
                    color: Theme.progressTrack

                    Rectangle {
                        width: parent.width * Math.max(0, Math.min(1, tile.progress))
                        height: parent.height
                        color: Theme.accent
                    }
                }
            }

            Column {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: thumbnail.bottom
                anchors.topMargin: Theme.space1
                spacing: Theme.space1 / 2

                Text {
                    text: "E" + tile.modelData
                    color: Theme.accent
                    font.pixelSize: Theme.fontLabel
                    font.weight: Theme.weightStrong
                }

                Text {
                    width: parent.width
                    text: tile.episodeTitle
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }

            FocusFrame {
                active: tile.activeFocus
            }

            MouseArea {
                id: pointer

                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    grid.active = true
                    episodeView.currentIndex = tile.index
                    grid.episodeActivated(tile.modelData)
                }
            }
        }
    }
}
