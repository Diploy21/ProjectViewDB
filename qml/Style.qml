pragma Singleton
import QtQuick

QtObject {
    // ── Palette ────────────────────────────────────────────────────────────
    readonly property color bg:          "#0f1117"
    readonly property color surface:     "#1a1d27"
    readonly property color surfaceHigh: "#222638"
    readonly property color border:      "#2e3348"
    readonly property color accent:      "#4f8ef7"
    readonly property color accentHover: "#6ba3ff"
    readonly property color accentDim:   "#2a4a8a"
    readonly property color success:     "#34c472"
    readonly property color warning:     "#f5a623"
    readonly property color danger:      "#e05252"
    readonly property color textPrimary: "#e8eaf0"
    readonly property color textSec:     "#8a8fa8"
    readonly property color textDim:     "#555970"

    // ── Gantt depth colours ────────────────────────────────────────────────
    readonly property var depthColors: [
        "#4f8ef7", "#34c472", "#f5a623", "#c97ef5", "#e05252"
    ]

    // ── Typography ─────────────────────────────────────────────────────────
    readonly property string fontFamily: "Inter"
    readonly property int    fontSizeS:   11
    readonly property int    fontSizeM:   13
    readonly property int    fontSizeL:   15
    readonly property int    fontSizeXL:  20

    // ── Metrics ────────────────────────────────────────────────────────────
    readonly property int radius:     6
    readonly property int radiusLg:   10
    readonly property int padding:    12
    readonly property int paddingLg:  20
    readonly property int itemHeight: 36
    readonly property int inputH:     34
    readonly property int headerH:    42
}
