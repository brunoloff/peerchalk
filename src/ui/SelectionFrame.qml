pragma ComponentBehavior: Bound

import QtQuick

// What the selection tool shows over the board: a frame with handles around the chosen
// strokes and pictures, and the rectangle being dragged to choose. The canvas handles the
// pointer; this only draws.
Item {
    id: layer

    required property BoardCanvas canvas
    readonly property rect frame: canvas.selectionFrame
    readonly property rect band: canvas.selectionBand
    readonly property bool chosen: frame.width > 0 || frame.height > 0

    Rectangle { // the rectangle being dragged
        visible: layer.band.width > 0 || layer.band.height > 0
        x: layer.band.x
        y: layer.band.y
        width: layer.band.width
        height: layer.band.height
        color: Qt.alpha(Theme.accent, 0.08)
        border.color: Theme.accent
        border.width: 1
    }

    Rectangle {
        id: outline

        objectName: "selectionFrame"
        visible: layer.chosen
        x: layer.frame.x
        y: layer.frame.y
        width: layer.frame.width
        height: layer.frame.height
        color: "transparent"
        border.color: Theme.accent
        border.width: 1.5
        radius: 2

        Repeater {
            model: [
                Qt.point(0, 0), Qt.point(0.5, 0), Qt.point(1, 0), Qt.point(1, 0.5),
                Qt.point(1, 1), Qt.point(0.5, 1), Qt.point(0, 1), Qt.point(0, 0.5)
            ]

            delegate: Rectangle {
                required property point modelData
                readonly property bool corner: modelData.x !== 0.5 && modelData.y !== 0.5

                // Sides of a small frame would crowd its corners.
                visible: corner || (modelData.x === 0.5 ? outline.width : outline.height) > 44
                width: 10
                height: 10
                radius: corner ? 2 : 5
                x: modelData.x * outline.width - width / 2
                y: modelData.y * outline.height - height / 2
                color: Theme.surface
                border.color: Theme.accent
                border.width: 1.5
            }
        }
    }
}
