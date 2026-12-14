import QtQuick
import QtQuick.Controls

// The board's name in its title panel. Its admin renames it there: a double click turns
// the name into a field, Enter or a click elsewhere keeps what was typed, Esc leaves it.
Item {
    id: title

    required property string boardId
    required property string boardName
    readonly property bool editing: field.visible

    function edit() {
        if (!Library.isBoardAdmin(boardId))
            return; // as in the board's settings, only the admin renames it
        field.text = boardName;
        field.visible = true;
        field.forceActiveFocus();
        field.selectAll();
    }

    function commit() {
        const name = field.text.trim();
        field.visible = false;
        if (name.length > 0 && name !== boardName)
            Library.renameBoard(boardId, name);
    }

    implicitWidth: editing ? Math.max(180, label.implicitWidth + 48) : label.implicitWidth
    implicitHeight: label.implicitHeight

    Label {
        id: label

        objectName: "boardTitle"
        visible: !title.editing
        text: title.boardName
        font.weight: Font.DemiBold
        color: Theme.ink
    }

    TapHandler {
        enabled: !title.editing
        onDoubleTapped: title.edit()
    }

    PaperField {
        id: field

        objectName: "boardTitleField"
        visible: false
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        implicitHeight: label.implicitHeight + 8
        leftPadding: 6
        rightPadding: 6
        font.pixelSize: label.font.pixelSize
        font.weight: Font.DemiBold
        maximumLength: 120
        Accessible.name: qsTr("Board name")
        onAccepted: title.commit()
        onActiveFocusChanged: {
            if (!activeFocus && visible)
                title.commit();
        }
        Keys.onEscapePressed: visible = false
    }
}
