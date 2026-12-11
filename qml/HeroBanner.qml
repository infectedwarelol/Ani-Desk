import QtQuick
import QtQuick.Controls

FocusScope {
    id: hero

    property var shows: []
    property bool failed: false
    property int currentIndex: 0
    readonly property int slideCount: Math.min(Theme.heroSlideCount, shows.length)
    readonly property var show: slideCount > 0 ? shows[Math.min(currentIndex, slideCount - 1)] : ({})
    readonly property bool hasShow: show.title !== undefined && show.title !== ""
    readonly property string synopsis: Theme.plainText(show.description)
    readonly property string metaLine: Theme.metaLine(show)
    readonly property bool favorite: isFavoriteShow(library.favorites)
    readonly property bool paused: heroHover.hovered || hero.activeFocus

    signal playRequested(var show)
    signal detailsRequested(var show)
    signal downRequested()
    signal upRequested()
    signal retryRequested()

    function isFavoriteShow(favorites) {
        return favorites.length >= 0 && library.isFavorite(hero.show.title)
    }

    function focusPrimary() {
        if (hero.hasShow) {
            playButton.forceActiveFocus()
        } else if (hero.failed) {
            retryButton.forceActiveFocus()
        }
    }

    function showSlide(index) {
        hero.currentIndex = index
    }

    implicitHeight: Theme.heroHeight
    height: implicitHeight
    clip: true

    Keys.onDownPressed: function (event) {
        hero.downRequested()
        event.accepted = true
    }

    Keys.onUpPressed: function (event) {
        hero.upRequested()
        event.accepted = true
    }

    HoverHandler {
        id: heroHover
    }

    Timer {
        interval: Theme.heroRotationInterval
        repeat: true
        running: hero.slideCount > 1 && !hero.paused
        onTriggered: hero.currentIndex = (hero.currentIndex + 1) % hero.slideCount
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
    }

    Repeater {
        model: hero.slideCount

        Image {
            required property int index

            anchors.fill: parent
            source: Theme.imageSource(hero.shows[index].bannerUrl)
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            opacity: index === hero.currentIndex ? 1 : 0

            Behavior on opacity {
                NumberAnimation {
                    duration: Theme.durationCrossfade
                }
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: parent.width * 0.65

        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Theme.background }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: parent.height * 0.7

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Theme.background }
        }
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.space6
        width: Math.min(hero.width * 0.46, 560)
        spacing: Theme.space2
        visible: hero.hasShow

        Text {
            width: parent.width
            text: hero.show.title || ""
            color: Theme.primaryText
            font.pixelSize: Theme.fontDisplay
            font.weight: Theme.weightStrong
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            text: hero.metaLine
            color: Theme.muted
            font.pixelSize: Theme.fontLabel
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            text: hero.synopsis
            color: Theme.primaryText
            opacity: 0.85
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }

        Row {
            spacing: Theme.space2
            topPadding: Theme.space1

            Button {
                id: playButton

                text: "Play"
                highlighted: true
                activeFocusOnTab: true
                onClicked: hero.playRequested(hero.show)
                Keys.onReturnPressed: playButton.clicked()

                FocusFrame {
                    active: playButton.activeFocus
                }
            }

            Button {
                id: detailsButton

                text: "Details"
                activeFocusOnTab: true
                onClicked: hero.detailsRequested(hero.show)
                Keys.onReturnPressed: detailsButton.clicked()

                FocusFrame {
                    active: detailsButton.activeFocus
                }
            }

            Button {
                id: favoriteButton

                text: hero.favorite ? "In My List" : "My List"
                activeFocusOnTab: true
                onClicked: library.toggleFavorite(hero.show)
                Keys.onReturnPressed: favoriteButton.clicked()

                FocusFrame {
                    active: favoriteButton.activeFocus
                }
            }
        }

        Row {
            id: slideDots

            spacing: Theme.space1
            topPadding: Theme.space3
            visible: hero.slideCount > 1

            Repeater {
                model: hero.slideCount

                Item {
                    id: dot

                    required property int index

                    width: 24
                    height: 16
                    activeFocusOnTab: true
                    Keys.onReturnPressed: hero.showSlide(dot.index)

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Theme.progressHeight
                        color: dot.index === hero.currentIndex ? Theme.primaryText : Theme.progressTrack
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: hero.showSlide(dot.index)
                    }

                    FocusFrame {
                        active: dot.activeFocus
                    }
                }
            }
        }
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: Theme.pageMargin
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.space6
        width: Math.min(hero.width * 0.46, 560)
        spacing: Theme.space2
        visible: !hero.hasShow && hero.failed

        Text {
            width: parent.width
            text: "Could not load titles"
            color: Theme.primaryText
            font.pixelSize: Theme.fontHeading
            font.weight: Theme.weightStrong
            wrapMode: Text.WordWrap
        }

        Text {
            width: parent.width
            text: "Check your connection, then try again."
            color: Theme.muted
            font.pixelSize: Theme.fontLabel
            wrapMode: Text.WordWrap
        }

        Button {
            id: retryButton

            topPadding: Theme.space1
            text: "Retry"
            highlighted: true
            activeFocusOnTab: true
            onClicked: hero.retryRequested()
            Keys.onReturnPressed: retryButton.clicked()

            FocusFrame {
                active: retryButton.activeFocus
            }
        }
    }
}
