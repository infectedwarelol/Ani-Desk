import QtQuick

FocusScope {
    id: grid

    property var episodes: []
    property string showTitle: ""
    property bool active: false
    property int progressRevision: 0
    readonly property int columns: Math.max(1, Math.floor(episodeView.width / episodeView.cellWidth))

    signal episodeActivated(string episode)
    signal exitedUp()

    function activate() {
        if (episodes.length === 0) {
            return
        }
        active = true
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
        clip: true
        cellWidth: 224
        cellHeight: 128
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

            readonly property real progress: grid.progressRevision >= 0 ? library.episodeProgress(grid.showTitle, modelData) : 0

            x: Theme.focusWidth
            width: episodeView.cellWidth - Theme.space2
            height: episodeView.cellHeight - Theme.space2
            activeFocusOnTab: true
            focus: GridView.isCurrentItem && grid.active

            Keys.onPressed: function (event) {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                    grid.episodeActivated(tile.modelData)
                    event.accepted = true
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: Theme.radius
                color: Theme.surface

                Text {
                    anchors.centerIn: parent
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

            FocusFrame {
                active: tile.activeFocus
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    grid.active = true
                    episodeView.currentIndex = tile.index
                    grid.episodeActivated(tile.modelData)
                }
            }
        }
    }
}
