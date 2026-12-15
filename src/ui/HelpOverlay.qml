pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes

// The help overlay of a board: everything is dimmed except the things of the interface,
// each with its name, its keys and an arrow pointing at it, and a card lists what the
// keyboard and mouse do on the board itself. A click or Esc closes it.
Item {
    id: help

    required property Item scope // searched for the things the notes point at
    required property BoardCanvas canvas
    property bool shown: false
    // The notes whose things are on screen: {target, title, keys, hint, side}.
    property var placed: []
    // The part of the overlay over the board, between the names of the tools on the left
    // and the names of what is in the side panel on the right.
    readonly property real clearLeft: {
        let left = 0;
        for (let i = 0; i < noteItems.count; ++i) {
            const note = noteItems.itemAt(i) as HelpNote;
            if (note !== null && note.side === "right" && note.hint.length === 0)
                left = Math.max(left, note.labelRight);
        }
        return left + 28;
    }
    readonly property real clearRight: {
        let right = help.width;
        for (let i = 0; i < noteItems.count; ++i) {
            const note = noteItems.itemAt(i) as HelpNote;
            if (note !== null && note.side === "left")
                right = Math.min(right, note.labelLeft);
        }
        return right - 28;
    }

    // What is pointed at, by objectName, and the side its name goes on.
    readonly property var notes: [
        { name: "boardTitlePanel", side: "right", title: qsTr("This board"), keys: [],
          hint: qsTr("Back to your boards · who is here · connection · export as PDF") },
        { name: "tool" + BoardCanvas.Select, side: "right", title: qsTr("Select"), keys: ["S"], hint: "" },
        { name: "tool" + BoardCanvas.Pen, side: "right", title: qsTr("Pen"), keys: ["P"], hint: "" },
        { name: "tool" + BoardCanvas.Highlighter, side: "right", title: qsTr("Highlighter"), keys: ["M"], hint: "" },
        { name: "tool" + BoardCanvas.Text, side: "right", title: qsTr("Text"), keys: ["T"], hint: "" },
        { name: "tool" + BoardCanvas.Eraser, side: "right", title: qsTr("Eraser"), keys: ["E"], hint: "" },
        { name: "tool" + BoardCanvas.Pan, side: "right", title: qsTr("Pan"), keys: ["H"], hint: "" },
        { name: "insertPicture", side: "right", title: qsTr("Picture"), keys: ["I"], hint: "" },
        { name: "undoButton", side: "right", title: qsTr("Undo"), keys: ["Ctrl", "Z"], hint: "" },
        { name: "helpButton", side: "right", title: qsTr("This help"), keys: ["?"], hint: "" },
        { name: "columnRuler", side: "below", title: qsTr("Columns"), keys: [],
          hint: qsTr("Rename, add or delete a column · import a PDF") },
        { name: "inspectorTabs", side: "left", title: qsTr("Tool or page settings"), keys: [], hint: "" },
        { name: "colorPalette", side: "left", title: qsTr("Colours"), keys: [],
          hint: qsTr("+ adds one of your own") },
        { name: "quickColors", side: "left", title: qsTr("Quick colours"), keys: ["1", "…", "9"],
          hint: qsTr("Ctrl + number sets one") },
        { name: "penWidths", side: "left", title: qsTr("Line width"), keys: [], hint: "" },
        { name: "panelNavigator", side: "left", title: qsTr("Map"), keys: [],
          hint: qsTr("Click to go there") },
        { name: "floatingNavigator", side: "left", title: qsTr("Map"), keys: [],
          hint: qsTr("Click to go there") }
    ]

    // What the keyboard and mouse do on the board: a name, then keys and words in turn.
    readonly property var gestures: [
        { name: qsTr("Move around"), parts: [qsTr("scroll, or drag with the right mouse button")] },
        { name: qsTr("Zoom"), parts: ["Ctrl", qsTr("+ scroll"), "Ctrl +", "Ctrl −"] },
        { name: qsTr("See all of it"), parts: ["Shift 1", qsTr("·  back to 100%"), "Ctrl 0"] },
        { name: qsTr("What you selected"), parts: [qsTr("drag to move, pull a corner to resize"), "Del", "Esc"] },
        { name: "", parts: ["Arrows", qsTr("nudge it  ·  a colour recolours it")] },
        { name: "", parts: ["Ctrl C", "Ctrl X", "Ctrl V", qsTr("copy, cut, paste")] },
        { name: qsTr("Select more"), parts: ["Shift", qsTr("or"), "Ctrl", qsTr("+ click or drag  ·  everything"), "Ctrl A"] },
        { name: qsTr("Pictures"), parts: [qsTr("drop a file on the board, or paste"), "Ctrl V"] },
        { name: qsTr("Pages"), pages: true,
          parts: [qsTr("tick the circle beside a page, then"), "Alt ↑", "Alt ↓", "Del"] }
    ]

    function find(item: Item, name: string): Item {
        if (item.objectName === name)
            return item;
        for (const child of item.children) {
            const found = child.visible ? help.find(child, name) : null;
            if (found !== null)
                return found;
        }
        return null;
    }

    function show() {
        const found = [];
        for (const note of help.notes) {
            const item = help.find(help.scope, note.name);
            if (item === null || item.width <= 0)
                continue;
            const target = item.mapToItem(help, 0, 0, item.width, item.height);
            found.push({ target: target, title: note.title, keys: note.keys, hint: note.hint, side: note.side });
        }
        help.canvas.clearSelection(); // their Esc and Del would compete with closing this
        help.canvas.clearPageSelection();
        help.placed = found;
        help.shown = true;
    }

    function toggle() {
        if (help.shown)
            help.shown = false;
        else
            help.show();
    }

    Shortcut {
        sequences: ["?", "Shift+?", "F1"]
        onActivated: help.toggle()
        onActivatedAmbiguously: help.toggle() // Shift+/ can match both ways of writing "?"
    }

    Shortcut {
        sequence: "Escape"
        enabled: help.shown
        onActivated: help.shown = false
    }

    // The dimmed view as SVG path data: all of it, with a hole for each thing pointed at.
    function dimPath(): string {
        let path = "M0 0H" + help.width + "V" + help.height + "H0Z";
        const r = Theme.controlRadius + 3;
        for (const note of help.placed) {
            const t = note.target;
            const x = t.x - 3, y = t.y - 3, w = t.width + 6, h = t.height + 6;
            path += "M" + (x + r) + " " + y + "h" + (w - 2 * r) + "a" + r + " " + r + " 0 0 1 " + r + " " + r
                  + "v" + (h - 2 * r) + "a" + r + " " + r + " 0 0 1 -" + r + " " + r
                  + "h-" + (w - 2 * r) + "a" + r + " " + r + " 0 0 1 -" + r + " -" + r
                  + "v-" + (h - 2 * r) + "a" + r + " " + r + " 0 0 1 " + r + " -" + r + "Z";
        }
        return path;
    }

    visible: opacity > 0
    opacity: shown ? 1 : 0
    onWidthChanged: shown = false // the notes were placed for another size
    onHeightChanged: shown = false
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Help: what is where, and its keys")

    Behavior on opacity {
        NumberAnimation {
            duration: 140
        }
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillColor: Qt.rgba(0.075, 0.07, 0.065, 0.88)
            fillRule: ShapePath.OddEvenFill

            PathSvg {
                path: help.dimPath()
            }
        }
    }

    MouseArea { // nothing under the overlay reacts; a click closes it
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onClicked: help.shown = false
        onWheel: wheel => wheel.accepted = true
    }

    Repeater {
        id: noteItems

        model: help.placed

        delegate: HelpNote {
            required property var modelData

            anchors.fill: parent
            target: modelData.target
            title: modelData.title
            keys: modelData.keys
            hint: modelData.hint
            side: modelData.side
        }
    }

    Rectangle { // what the keyboard and mouse do on the board
        id: card

        readonly property real room: help.clearRight - help.clearLeft
        readonly property real nameWidth: 128

        objectName: "helpCard"
        visible: room >= 340
        width: Math.min(560, room)
        height: rows.implicitHeight + 40
        x: help.clearLeft + (room - width) / 2
        y: Math.round((help.height - height) / 2)
        radius: Theme.panelRadius
        color: Qt.rgba(0.17, 0.165, 0.155, 0.97)
        border.color: Qt.rgba(1, 1, 1, 0.22)

        ColumnLayout {
            id: rows

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: 22
            spacing: 10

            Label {
                text: qsTr("On the board")
                font.family: Theme.headingFont
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: "white"
            }

            Repeater {
                model: help.gestures

                delegate: RowLayout {
                    id: gesture

                    required property var modelData

                    Layout.fillWidth: true
                    visible: modelData.pages !== true || help.canvas.pageBoard
                    spacing: 6

                    Label {
                        Layout.preferredWidth: card.nameWidth
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 2
                        text: gesture.modelData.name
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        color: "white"
                    }

                    Flow { // keys and words in turn, wrapping in a narrow card
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: gesture.modelData.parts

                            delegate: Loader {
                                id: part

                                required property string modelData
                                readonly property bool isKey: /^(Ctrl|Shift|Alt|Del|Esc|Arrows)( .+)?$/.test(modelData)

                                sourceComponent: isKey ? keyPart : wordPart

                                Component {
                                    id: keyPart

                                    KeyCap {
                                        key: part.modelData
                                    }
                                }

                                Component {
                                    id: wordPart

                                    Label {
                                        height: 22
                                        verticalAlignment: Text.AlignVCenter
                                        text: part.modelData
                                        font.pixelSize: 13
                                        color: Qt.rgba(1, 1, 1, 0.82)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Label {
        anchors.horizontalCenter: card.visible ? card.horizontalCenter : parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        text: qsTr("Click anywhere or press Esc to close")
        font.pixelSize: 12
        color: Qt.rgba(1, 1, 1, 0.7)
    }
}
