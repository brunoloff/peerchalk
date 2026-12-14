import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// What to do with the pages chosen on a page board: move them up or down, delete them, or
// let them go. Shown at the bottom of the board while pages are chosen.
Panel {
    id: bar

    required property BoardCanvas canvas
    readonly property int count: canvas.selectedPages.length

    signal deleteRequested(int count)

    visible: count > 0 && !canvas.readOnly
    implicitWidth: row.implicitWidth + 20
    implicitHeight: row.implicitHeight + 12
    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Chosen pages")

    RowLayout {
        id: row

        anchors.centerIn: parent
        spacing: 4

        Label {
            Layout.leftMargin: 6
            Layout.rightMargin: 8
            text: bar.count === 1 ? qsTr("1 page chosen") : qsTr("%1 pages chosen").arg(bar.count)
            font.weight: Font.DemiBold
            color: Theme.ink
        }

        RailButton {
            objectName: "movePagesUp"
            implicitWidth: 38
            implicitHeight: 38
            text: qsTr("Move up (Alt+↑)")
            iconPath: Icons.arrowUp
            onClicked: bar.canvas.moveSelectedPages(true)
        }

        RailButton {
            objectName: "movePagesDown"
            implicitWidth: 38
            implicitHeight: 38
            text: qsTr("Move down (Alt+↓)")
            iconPath: Icons.arrowDown
            onClicked: bar.canvas.moveSelectedPages(false)
        }

        RailButton {
            objectName: "deletePages"
            implicitWidth: 38
            implicitHeight: 38
            text: qsTr("Delete (Del)")
            iconPath: Icons.trash
            onClicked: bar.deleteRequested(bar.count)
        }

        Rectangle {
            Layout.margins: 4
            implicitWidth: 1
            implicitHeight: 22
            color: Theme.border
        }

        RailButton {
            implicitWidth: 38
            implicitHeight: 38
            text: qsTr("Done (Esc)")
            iconPath: Icons.close
            onClicked: bar.canvas.clearPageSelection()
        }
    }
}
