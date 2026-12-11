pragma Singleton

import QtQuick

QtObject {
    readonly property color background: "#0E0F13"
    readonly property color surface: "#181A21"
    readonly property color accent: "#2BD4B4"
    readonly property color secondary: "#FFB547"
    readonly property color primaryText: "#F2F3F5"
    readonly property color muted: "#9AA0AA"
    readonly property color progressTrack: "#303440"

    readonly property int cardWidth: 180
    readonly property int cardHeight: 270
    readonly property int cardSpacing: 18
    readonly property int pageMargin: 48
    readonly property int radius: 8
    readonly property int focusWidth: 2
    readonly property int animationDuration: 160
    readonly property string monospaceFamily: "monospace"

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
