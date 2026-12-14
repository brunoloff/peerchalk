pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Shapes

// One note of the help overlay: a ring around a thing of the interface, its name and keys
// beside it, and an arrow from the name to the thing. Fills the overlay.
Item {
    id: note

    required property rect target // the thing, in the overlay's coordinates
    required property string title
    required property var keys    // the keys that do the same, as shown on key caps
    required property string hint // a few words more, or ""
    required property string side // where the name goes: "left", "right", "above" or "below"

    readonly property real gap: 40 // between the thing and its name
    // Where the name is, for laying out what goes between the notes.
    readonly property real labelLeft: label.x
    readonly property real labelRight: label.x + label.width
    readonly property bool beside: side === "left" || side === "right"
    readonly property real middleX: target.x + target.width / 2
    readonly property real middleY: target.y + target.height / 2
    // The arrow: from the name's edge to just outside the ring.
    readonly property point tip: side === "right" ? Qt.point(target.x + target.width + 7, middleY)
        : side === "left" ? Qt.point(target.x - 7, middleY)
        : side === "below" ? Qt.point(middleX, target.y + target.height + 7)
        : Qt.point(middleX, target.y - 7)
    readonly property point tail: side === "right" ? Qt.point(label.x - 8, label.y + label.height / 2)
        : side === "left" ? Qt.point(label.x + label.width + 8, label.y + label.height / 2)
        : side === "below" ? Qt.point(Math.max(label.x + 12, Math.min(label.x + label.width - 12, middleX)), label.y - 6)
        : Qt.point(Math.max(label.x + 12, Math.min(label.x + label.width - 12, middleX)), label.y + label.height + 6)

    // An arrow as SVG path data: the line, then the two strokes of its head.
    function arrow(from: point, to: point): string {
        const angle = Math.atan2(to.y - from.y, to.x - from.x);
        const head = 7;
        const wing = side => (to.x - head * Math.cos(angle + side * 0.45)) + " "
                           + (to.y - head * Math.sin(angle + side * 0.45));
        return "M" + from.x + " " + from.y + "L" + to.x + " " + to.y
             + "M" + wing(1) + "L" + to.x + " " + to.y + "L" + wing(-1);
    }

    Rectangle { // the ring
        x: note.target.x - 3
        y: note.target.y - 3
        width: note.target.width + 6
        height: note.target.height + 6
        radius: Theme.controlRadius + 3
        color: "transparent"
        border.color: Qt.rgba(1, 1, 1, 0.9)
        border.width: 1.5
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: Qt.rgba(1, 1, 1, 0.9)
            strokeWidth: 1.5
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: note.arrow(note.tail, note.tip)
            }
        }
    }

    Column {
        id: label

        spacing: 3
        x: Math.max(12, Math.min(note.width - width - 12,
            note.side === "right" ? note.target.x + note.target.width + note.gap
            : note.side === "left" ? note.target.x - note.gap - width
            : note.middleX - width / 2))
        y: Math.max(12, Math.min(note.height - height - 12,
            note.beside ? note.middleY - height / 2
            : note.side === "below" ? note.target.y + note.target.height + note.gap
            : note.target.y - note.gap - height))

        Row {
            anchors.right: note.side === "left" ? parent.right : undefined
            spacing: 6

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: note.title
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: "white"
            }

            Repeater {
                model: note.keys

                delegate: KeyCap {
                    required property string modelData

                    anchors.verticalCenter: parent.verticalCenter
                    key: modelData
                }
            }
        }

        Label {
            anchors.right: note.side === "left" ? parent.right : undefined
            visible: note.hint.length > 0
            text: note.hint
            font.pixelSize: 12
            color: Qt.rgba(1, 1, 1, 0.78)
        }
    }
}
