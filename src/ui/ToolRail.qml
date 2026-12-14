pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// The vertical tool picker on the left of the board.
Panel {
    id: rail

    required property BoardCanvas canvas

    signal pictureRequested
    signal helpRequested

    implicitWidth: column.implicitWidth + 12
    implicitHeight: column.implicitHeight + 12
    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Drawing tools")

    ColumnLayout {
        id: column

        anchors.centerIn: parent
        spacing: 4

        Repeater {
            model: [
                { tool: BoardCanvas.Select, text: qsTr("Select (S)"), icon: Icons.select },
                { tool: BoardCanvas.Pen, text: qsTr("Pen (P)"), icon: Icons.pen },
                { tool: BoardCanvas.Highlighter, text: qsTr("Highlighter (M)"), icon: Icons.highlighter },
                { tool: BoardCanvas.Text, text: qsTr("Text (T)"), icon: Icons.text },
                { tool: BoardCanvas.Eraser, text: qsTr("Eraser (E)"), icon: Icons.eraser },
                { tool: BoardCanvas.Pan, text: qsTr("Pan (H)"), icon: Icons.pan }
            ]

            delegate: RailButton {
                required property var modelData

                objectName: "tool" + modelData.tool
                text: modelData.text
                iconPath: modelData.icon
                selected: rail.canvas.tool === modelData.tool
                onClicked: rail.canvas.tool = modelData.tool
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.margins: 4
            implicitHeight: 1
            color: Theme.border
        }

        RailButton {
            objectName: "insertPicture"
            text: qsTr("Insert picture (I) · or drop or paste one")
            iconPath: Icons.picture
            enabled: !rail.canvas.readOnly
            onClicked: rail.pictureRequested()
        }

        RailButton {
            objectName: "undoButton"
            text: qsTr("Undo (Ctrl+Z)")
            iconPath: Icons.undo
            enabled: rail.canvas.canUndo && !rail.canvas.readOnly
            onClicked: rail.canvas.undo()
        }

        RailButton {
            objectName: "helpButton"
            text: qsTr("What is where, and its keys (?)")
            iconPath: Icons.help
            onClicked: rail.helpRequested()
        }
    }
}
