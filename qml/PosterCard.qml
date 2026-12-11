import QtQuick

FocusScope {
    id: card

    property var show: ({})
    property bool showProgress: false
    property real progress: 0
    readonly property string titleText: show.title || ""
    readonly property string posterSource: Theme.imageSource(show.coverUrl)

    signal activated(var show)

    implicitWidth: Theme.cardWidth
    implicitHeight: Theme.cardHeight + titleLabel.implicitHeight + 12
    width: implicitWidth
    height: implicitHeight
    activeFocusOnTab: true

    Keys.onPressed: function (event) {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
            card.activated(card.show)
            event.accepted = true
        } else if (event.key === Qt.Key_F && !event.isAutoRepeat) {
            library.toggleFavorite(card.show)
            event.accepted = true
        }
    }

    HoverHandler {
        id: hover
    }

    TapHandler {
        onTapped: {
            card.forceActiveFocus()
            card.activated(card.show)
        }
    }

    Item {
        id: posterArea

        width: Theme.cardWidth
        height: Theme.cardHeight
        transformOrigin: Item.Center
        scale: card.activeFocus || hover.hovered ? 1.08 : 1

        Behavior on scale {
            NumberAnimation {
                duration: Theme.animationDuration
                easing.type: Easing.OutCubic
            }
        }

        Rectangle {
            id: posterFrame

            anchors.fill: parent
            radius: Theme.radius
            color: Theme.surface
            clip: true

            Image {
                id: poster

                anchors.fill: parent
                source: card.posterSource
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                visible: status === Image.Ready
            }

            Text {
                anchors.fill: parent
                anchors.margins: 14
                visible: !poster.visible
                text: card.titleText
                color: Theme.primaryText
                font.pixelSize: 16
                font.bold: true
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                maximumLineCount: 6
            }

            Rectangle {
                visible: card.showProgress
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 5
                color: Theme.progressTrack

                Rectangle {
                    width: parent.width * Math.max(0, Math.min(1, card.progress))
                    height: parent.height
                    color: Theme.accent
                }
            }
        }

        FocusFrame {
            active: card.activeFocus
        }
    }

    Text {
        id: titleLabel

        anchors.top: posterArea.bottom
        anchors.topMargin: 12
        anchors.left: parent.left
        width: Theme.cardWidth
        text: card.titleText
        color: card.activeFocus ? Theme.accent : Theme.primaryText
        font.pixelSize: 14
        elide: Text.ElideRight
        maximumLineCount: 1
    }
}
