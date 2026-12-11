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
    implicitHeight: Theme.cardFootprintHeight
    width: implicitWidth
    height: implicitHeight
    activeFocusOnTab: true
    scale: card.activeFocus || hover.hovered ? 1.08 : 1.0
    z: card.activeFocus || hover.hovered ? 2 : 0
    transformOrigin: Item.Bottom

    Behavior on scale {
        NumberAnimation {
            duration: Theme.durationNormal
            easing.type: Easing.OutCubic
        }
    }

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

    Rectangle {
        id: posterFrame

        width: Theme.cardWidth
        height: Theme.cardHeight
        radius: Theme.radius
        color: hover.hovered ? Theme.surfaceRaised : Theme.surface

        Behavior on color {
            ColorAnimation {
                duration: Theme.durationFast
            }
        }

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
            anchors.margins: Theme.space2
            visible: !poster.visible
            text: card.titleText
            color: Theme.primaryText
            font.pixelSize: Theme.fontBody
            font.weight: Theme.weightStrong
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
            height: Theme.progressHeight
            color: Theme.progressTrack

            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, card.progress))
                height: parent.height
                color: Theme.accent
            }
        }

        FocusFrame {
            active: card.activeFocus
        }
    }

    Text {
        id: titleLabel

        anchors.top: posterFrame.bottom
        anchors.topMargin: Theme.space1
        anchors.left: parent.left
        width: Theme.cardWidth
        height: Theme.cardLabelHeight
        text: card.titleText
        color: card.activeFocus ? Theme.accent : Theme.primaryText
        font.pixelSize: Theme.fontLabel
        elide: Text.ElideRight
        maximumLineCount: 1
    }
}
