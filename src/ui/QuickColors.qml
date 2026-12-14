pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// The nine colours the keys 1 to 9 choose, each under its number. Ctrl and a number gives
// that key the current pen colour.
Row {
    id: quick

    required property BoardCanvas canvas

    spacing: 4

    Repeater {
        model: Library.quickColors

        delegate: Column {
            id: slot

            required property string modelData
            required property int index

            spacing: 2

            ColorSwatch {
                objectName: "quickColor" + (slot.index + 1)
                implicitWidth: 22
                implicitHeight: 22
                modelData: slot.modelData
                canvas: quick.canvas
                Accessible.name: qsTr("Colour %1, key %2").arg(slot.modelData).arg(slot.index + 1)
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Key %1 · Ctrl+%1 puts the current colour here").arg(slot.index + 1)
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: slot.index + 1
                font.pixelSize: 10
                font.family: Theme.monoFont
                color: Theme.muted
            }
        }
    }
}
