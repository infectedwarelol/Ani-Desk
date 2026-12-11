import QtQuick
import QtQuick.Controls

FocusScope {
    id: hero

    property var show: ({})
    readonly property bool hasShow: show.title !== undefined && show.title !== ""
    readonly property string synopsis: Theme.plainText(show.description)
    readonly property string metaLine: Theme.metaLine(show)
    readonly property bool favorite: isFavoriteShow(library.favorites)

    signal playRequested(var show)
    signal detailsRequested(var show)
    signal downRequested()

    function isFavoriteShow(favorites) {
        return favorites.length >= 0 && library.isFavorite(hero.show.title)
    }

    function focusPrimary() {
        playButton.forceActiveFocus()
    }

    implicitHeight: hasShow ? 500 : 0
    height: implicitHeight
    visible: hasShow

    Keys.onDownPressed: function (event) {
        hero.downRequested()
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
    }

    Image {
        id: banner

        anchors.fill: parent
        source: Theme.imageSource(hero.show.bannerUrl)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        visible: status === Image.Ready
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
        anchors.bottomMargin: 48
        width: Math.min(hero.width * 0.46, 560)
        spacing: 14

        Text {
            width: parent.width
            text: hero.show.title || ""
            color: Theme.primaryText
            font.pixelSize: 42
            font.bold: true
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            text: hero.metaLine
            color: Theme.muted
            font.pixelSize: 15
            elide: Text.ElideRight
        }

        Text {
            width: parent.width
            text: hero.synopsis
            color: Theme.primaryText
            opacity: 0.85
            font.pixelSize: 16
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }

        Row {
            spacing: 12
            topPadding: 8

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
    }
}
