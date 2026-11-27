pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Which of your projects a board is in. Every member of those projects can open it.
ColumnLayout {
    id: section

    required property string boardId
    required property var projects // Library.boardProjects entries

    signal changed()

    spacing: 6

    SectionLabel {
        text: qsTr("In projects")
    }

    Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: qsTr("Everyone in a ticked project is a member of this board.")
    }

    Repeater {
        model: section.projects

        delegate: CheckBox {
            id: projectBox

            required property var modelData

            text: projectBox.modelData.name
            checked: projectBox.modelData.included
            onToggled: {
                Library.setBoardInProject(section.boardId, projectBox.modelData.projectId, checked);
                section.changed();
            }
        }
    }
}
