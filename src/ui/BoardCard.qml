import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One board on the home screen: a live preview, its name and when it was last edited.
// Used as a GridView delegate over Library.boards.
AbstractButton {
    id: card

    required property string boardId
    required property string name
    required property date edited

    required property bool pending

    signal settingsRequested(string boardId)

    hoverEnabled: true
    Accessible.name: qsTr("Open board %1").arg(card.name)

    background: Rectangle {
        radius: Theme.panelRadius
        color: Theme.surface
        border.color: card.hovered ? Theme.accent : Theme.border
    }

    contentItem: ColumnLayout {
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 144
            Layout.margins: 6
            radius: Theme.controlRadius
            color: Theme.boardBackground
            clip: true

            BoardPreview {
                id: preview

                anchors.fill: parent
                // Depending on `edited` reloads the preview whenever the board is saved.
                boardState: card.edited.getTime() >= 0 ? Library.boardState(card.boardId) : ""
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            spacing: 4

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: card.name
                    elide: Text.ElideRight
                    font.weight: Font.DemiBold
                    color: Theme.ink
                }

                Label {
                    Layout.fillWidth: true
                    text: card.pending ? qsTr("Waiting for its admin to let you in")
                        : preview.pageBoard
                        ? qsTr("Pages · %1 · %2 · edited %3").arg(Format.count(preview.columnCount, qsTr("column"), qsTr("columns"))).arg(Format.count(preview.pageCount, qsTr("page"), qsTr("pages"))).arg(Format.relativeTime(card.edited))
                        : qsTr("Infinite board · edited %1").arg(Format.relativeTime(card.edited))
                    elide: Text.ElideRight
                    font.pixelSize: 12
                    color: Theme.muted
                }
            }

            RailButton {
                objectName: "boardSettings"
                implicitWidth: 36
                implicitHeight: 36
                text: qsTr("Settings for %1").arg(card.name)
                iconPath: Icons.settings
                onClicked: card.settingsRequested(card.boardId)
            }
        }
    }
}
