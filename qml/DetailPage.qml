import QtQuick
import QtQuick.Controls
import QtQuick.Window

FocusScope {
    id: detail

    objectName: "detailPage"
    focus: true

    property var show: ({})
    property bool autoPlay: false
    property var episodes: []
    property var episodeDetails: []
    property var relatedSeries: []
    property int relatedRequestedId: 0

    function requestRelatedSeries() {
        const id = detail.show.anilistId || 0
        if (id > 0 && id !== relatedRequestedId) {
            relatedRequestedId = id
            library.loadRelatedSeries(id)
        }
    }

    function focusFirstRelated() {
        const first = relatedRepeater.itemAt(0)
        if (first) {
            first.forceActiveFocus()
        } else {
            episodeGrid.activate()
        }
    }

    readonly property var qualityOptions: ["best", "1080p", "720p", "480p", "worst"]
    readonly property var savedEntry: library.continueWatching.find(entry => entry.title === detail.show.title) || null
    readonly property string resumeEpisode: savedEntry && savedEntry.episode ? savedEntry.episode : (episodes.length > 0 ? episodes[0] : "")
    readonly property bool favorite: isFavoriteShow(library.favorites)
    readonly property string backdropSource: Theme.imageSource(show.bannerUrl || show.coverUrl)
    readonly property string posterSource: Theme.imageSource(show.coverUrl)
    readonly property string synopsis: show.description || ""
    readonly property string metaLine: Theme.metaLine(show)

    function isFavoriteShow(favorites) {
        return favorites.length >= 0 && library.isFavorite(detail.show.title)
    }

    Component.onCompleted: {
        library.openShow(show)
        requestRelatedSeries()
    }
    Component.onDestruction: {
        if (library.busy && !library.playing)
            library.cancel()
    }

    Connections {
        target: library

        function onShowResolved(resolvedShow) {
            if (resolvedShow.query === detail.show.query && resolvedShow.anilistId === detail.show.anilistId) {
                detail.show = resolvedShow
                detail.requestRelatedSeries()
            }
        }

        function onEpisodesLoaded(title, episodeNames) {
            if (title !== detail.show.title) {
                return
            }
            detail.episodes = episodeNames
            detail.episodeDetails = []
            if (detail.autoPlay) {
                detail.autoPlay = false
                if (detail.resumeEpisode !== "") {
                    library.play(detail.show, detail.resumeEpisode)
                }
            }
        }

        function onRelatedSeriesLoaded(anilistId, shows) {
            if (anilistId === detail.relatedRequestedId) {
                detail.relatedSeries = shows
            }
        }

        function onEpisodeDetailsLoaded(title, details) {
            if (title === detail.show.title) {
                detail.episodeDetails = details
            }
        }
    }

    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Escape || event.key === Qt.Key_Backspace) {
            Window.window.goBack()
            event.accepted = true
        } else if (event.key === Qt.Key_F && !event.isAutoRepeat) {
            library.toggleFavorite(detail.show)
            event.accepted = true
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    Image {
        id: backdrop

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: parent.height * 0.6
        source: detail.backdropSource
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: parent.height * 0.6

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Theme.background }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        width: parent.width * 0.6
        height: parent.height * 0.6

        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Theme.background }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    Button {
        id: backButton

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: Theme.navHeight + Theme.space2
        text: "← Back"
        activeFocusOnTab: true
        onClicked: Window.window.goBack()
        Keys.onReturnPressed: backButton.clicked()

        FocusFrame {
            active: backButton.activeFocus
        }
    }

    Rectangle {
        id: posterFrame

        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.top: parent.top
        anchors.topMargin: Theme.navHeight + Theme.space2 * 5
        width: 208
        height: 312
        radius: Theme.radius
        color: Theme.surface

        Image {
            id: posterImage

            anchors.fill: parent
            source: detail.posterSource
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            visible: status === Image.Ready
        }

        Text {
            anchors.fill: parent
            anchors.margins: Theme.space2
            visible: !posterImage.visible
            text: detail.show.title || ""
            color: Theme.primaryText
            font.pixelSize: Theme.fontTitle
            font.weight: Theme.weightStrong
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            maximumLineCount: 8
        }
    }

    Column {
        id: infoColumn

        anchors.left: posterFrame.right
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        anchors.rightMargin: Theme.pageMargin
        anchors.top: posterFrame.top
        spacing: Theme.space2

        Text {
            width: parent.width
            text: detail.show.title || ""
            color: Theme.primaryText
            font.pixelSize: Theme.fontDisplay
            font.weight: Theme.weightStrong
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        Text {
            text: detail.metaLine
            color: Theme.muted
            font.pixelSize: Theme.fontLabel
        }

        Text {
            width: parent.width
            text: detail.synopsis
            textFormat: Text.StyledText
            color: Theme.primaryText
            opacity: 0.85
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
            maximumLineCount: 5
            elide: Text.ElideRight
        }

        Row {
            id: actionRow

            spacing: Theme.space2
            topPadding: Theme.space1

            Keys.onDownPressed: function (event) {
                detail.focusFirstRelated()
                event.accepted = true
            }

            Button {
                id: playButton

                text: detail.savedEntry ? "Resume" : "Play"
                highlighted: true
                enabled: detail.resumeEpisode !== ""
                activeFocusOnTab: true
                onClicked: library.play(detail.show, detail.resumeEpisode)
                Keys.onReturnPressed: playButton.clicked()

                FocusFrame {
                    active: playButton.activeFocus
                }
            }

            Button {
                id: favoriteButton

                text: detail.favorite ? "In My List" : "My List"
                activeFocusOnTab: true
                onClicked: library.toggleFavorite(detail.show)
                Keys.onReturnPressed: favoriteButton.clicked()

                FocusFrame {
                    active: favoriteButton.activeFocus
                }
            }

            Switch {
                id: dubSwitch

                text: "Dub"
                checked: library.mode === "dub"
                activeFocusOnTab: true
                onToggled: library.mode = checked ? "dub" : "sub"

                FocusFrame {
                    active: dubSwitch.activeFocus
                }
            }

            ComboBox {
                id: qualityBox

                width: 160
                model: detail.qualityOptions
                currentIndex: detail.qualityOptions.indexOf(library.quality)
                activeFocusOnTab: true
                onActivated: library.quality = currentText

                FocusFrame {
                    active: qualityBox.activeFocus
                }
            }
        }

        Flow {
            id: relatedFlow

            width: parent.width
            spacing: Theme.space1
            visible: detail.relatedSeries.length > 0

            Text {
                height: Theme.controlHeight
                text: "More in this series"
                color: Theme.muted
                font.pixelSize: Theme.fontLabel
                verticalAlignment: Text.AlignVCenter
                rightPadding: Theme.space1
            }

            Repeater {
                id: relatedRepeater

                model: detail.relatedSeries

                delegate: Button {
                    id: relatedButton

                    required property var modelData
                    required property int index

                    text: modelData.year > 0 ? modelData.title + " (" + modelData.year + ")" : modelData.title
                    height: Theme.controlHeight
                    activeFocusOnTab: true
                    onClicked: Window.window.showDetail(modelData, false)
                    Keys.onReturnPressed: relatedButton.clicked()
                    Keys.onLeftPressed: function (event) {
                        const previous = relatedRepeater.itemAt(relatedButton.index - 1)
                        if (previous) {
                            previous.forceActiveFocus()
                        }
                        event.accepted = true
                    }
                    Keys.onRightPressed: function (event) {
                        const next = relatedRepeater.itemAt(relatedButton.index + 1)
                        if (next) {
                            next.forceActiveFocus()
                        }
                        event.accepted = true
                    }
                    Keys.onUpPressed: function (event) {
                        playButton.forceActiveFocus()
                        event.accepted = true
                    }
                    Keys.onDownPressed: function (event) {
                        episodeGrid.activate()
                        event.accepted = true
                    }

                    FocusFrame {
                        active: relatedButton.activeFocus
                    }
                }
            }
        }
    }

    EpisodeGrid {
        id: episodeGrid

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: infoColumn.height > posterFrame.height ? infoColumn.bottom : posterFrame.bottom
        anchors.topMargin: Theme.space5
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.pageMargin
        anchors.rightMargin: Theme.pageMargin
        anchors.bottomMargin: Theme.space3
        episodes: detail.episodes
        details: detail.episodeDetails
        showTitle: detail.show.title || ""
        onEpisodeActivated: function (episode) {
            library.play(detail.show, episode)
        }
        onExitedUp: playButton.forceActiveFocus()
    }
}
