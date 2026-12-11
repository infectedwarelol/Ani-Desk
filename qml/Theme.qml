pragma Singleton

import QtQuick

QtObject {
    readonly property color background: "#0E0F13"
    readonly property color surface: "#181A21"
    readonly property color surfaceRaised: "#222530"
    readonly property color accent: "#2BD4B4"
    readonly property color secondary: "#FFB547"
    readonly property color danger: "#E5484D"
    readonly property color primaryText: "#F2F3F5"
    readonly property color muted: "#9AA0AA"
    readonly property color progressTrack: "#303440"
    readonly property color scrim: "#CC0E0F13"

    readonly property int space1: 8
    readonly property int space2: 16
    readonly property int space3: 24
    readonly property int space4: 32
    readonly property int space5: 40
    readonly property int space6: 48

    readonly property int pageMargin: 48
    readonly property int cardSpacing: 8
    readonly property int cardWidth: 176
    readonly property int cardHeight: 264
    readonly property int cardLabelHeight: 24
    readonly property int cardFootprintHeight: cardHeight + space1 + cardLabelHeight
    readonly property int heroHeight: 512
    readonly property int controlHeight: 48
    readonly property int navHeight: 64
    readonly property int chipHeight: 24
    readonly property int progressHeight: 4

    readonly property int radius: 2
    readonly property int focusWidth: 2

    readonly property int fontCaption: 12
    readonly property int fontLabel: 14
    readonly property int fontBody: 16
    readonly property int fontTitle: 20
    readonly property int fontHeading: 28
    readonly property int fontDisplay: 40
    readonly property int weightRegular: Font.Normal
    readonly property int weightStrong: Font.Medium
    readonly property string monospaceFamily: "monospace"

    readonly property int durationFast: 120
    readonly property int durationNormal: 220
    readonly property int durationCrossfade: 400

    readonly property int heroSlideCount: 5
    readonly property int heroRotationInterval: 8000

    function imageSource(url) {
        return url ? "image://cache/" + encodeURIComponent(url) : ""
    }

    function plainText(html) {
        return (html || "").replace(/<br\s*\/?>/gi, " ").replace(/<[^>]*>/g, "").replace(/\s+/g, " ").trim()
    }

    function metaLine(show) {
        return [
            show.year > 0 ? String(show.year) : "",
            show.score > 0 ? show.score + "% score" : "",
            show.episodesTotal > 0 ? show.episodesTotal + " episodes" : ""
        ].filter(part => part.length > 0).join("   ")
    }
}
