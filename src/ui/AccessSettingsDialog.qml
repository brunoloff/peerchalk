pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Everything about one project or board in one place: its name, who is asking to join,
// who has which role, how to invite people, which projects a board is in, and deleting or
// leaving it. What you may change follows your role.
PaperDialog {
    id: dialog

    property string itemId
    property bool board: false
    property string myRole: "none"
    readonly property bool canManage: myRole === "owner" || myRole === "admin"
    readonly property bool isAdmin: myRole === "admin"
    property string itemName
    property var people: []
    property var projects: []

    // Deleting asks on the home page, which owns those confirmations.
    signal deleteRequested(string itemId, bool board, string name)

    function show(id: string, isBoard: bool) {
        itemId = id;
        board = isBoard;
        refresh();
        nameField.text = itemName;
        open();
    }

    function refresh() {
        myRole = board ? Library.boardRole(itemId) : Library.projectRole(itemId);
        itemName = board ? Library.boardName(itemId) : Library.currentProjectName;
        people = board ? Library.boardPeople(itemId) : Library.projectPeople(itemId);
        projects = board ? Library.boardProjects(itemId) : [];
        requests.refresh();
        linkSection.refresh();
    }

    function rename() {
        const name = nameField.text.trim();
        if (name.length === 0 || name === itemName)
            return;
        if (board)
            Library.renameBoard(itemId, name);
        else
            Library.renameProject(itemId, name);
        refresh();
    }

    objectName: "accessSettingsDialog"
    title: board ? qsTr("Board settings") : qsTr("Project settings")
    width: Math.min(640, parent.width - 32)
    height: Math.min(implicitHeight, parent.height - 32)

    Connections {
        target: Library

        function onWorkspaceChanged() {
            if (dialog.opened)
                dialog.refresh();
        }
    }

    ScrollView {
        id: scroll

        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: scroll.availableWidth
            spacing: 14

            SectionLabel {
                text: qsTr("Name")
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                TextField {
                    id: nameField

                    objectName: "settingsName"
                    Layout.fillWidth: true
                    enabled: dialog.isAdmin
                    Accessible.name: qsTr("Name")
                    onAccepted: dialog.rename()
                }

                PaperButton {
                    visible: dialog.isAdmin
                    enabled: nameField.text.trim().length > 0 && nameField.text.trim() !== dialog.itemName
                    text: qsTr("Rename")
                    onClicked: dialog.rename()
                }
            }

            Label {
                Layout.fillWidth: true
                visible: !dialog.isAdmin
                wrapMode: Text.WordWrap
                color: Theme.muted
                font.pixelSize: 13
                text: qsTr("Only the admin renames it.")
            }

            JoinRequestsSection {
                id: requests

                Layout.fillWidth: true
                Layout.topMargin: 6
                itemId: dialog.canManage ? dialog.itemId : ""
                board: dialog.board
                onChanged: dialog.refresh()
            }

            AccessPeopleSection {
                Layout.fillWidth: true
                Layout.topMargin: 6
                itemId: dialog.itemId
                board: dialog.board
                myRole: dialog.myRole
                people: dialog.people
                onChanged: dialog.refresh()
            }

            InviteSection {
                Layout.fillWidth: true
                Layout.topMargin: 6
                visible: dialog.canManage
                itemId: dialog.itemId
                board: dialog.board
            }

            BoardLinkSection {
                id: linkSection

                Layout.fillWidth: true
                visible: dialog.board && dialog.canManage
                boardId: dialog.board ? dialog.itemId : ""
            }

            BoardProjectsSection {
                Layout.fillWidth: true
                Layout.topMargin: 6
                visible: dialog.projects.length > 0
                boardId: dialog.board ? dialog.itemId : ""
                projects: dialog.projects
                onChanged: dialog.refresh()
            }

            SectionLabel {
                Layout.topMargin: 6
                text: dialog.isAdmin ? qsTr("Delete") : qsTr("Leave")
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: Theme.muted
                    font.pixelSize: 13
                    text: dialog.isAdmin
                        ? (dialog.board ? qsTr("Deletes the board and its drawings for everyone.")
                                        : qsTr("Deletes the project for everyone. Boards you made stay with you."))
                        : qsTr("Removes it from this device. You can join again with an invite.")
                }

                PaperButton {
                    objectName: "settingsDelete"
                    destructive: true
                    text: dialog.isAdmin ? qsTr("Delete for everyone…")
                        : dialog.board ? qsTr("Remove from this device…") : qsTr("Leave project…")
                    onClicked: {
                        dialog.close();
                        dialog.deleteRequested(dialog.itemId, dialog.board, dialog.itemName);
                    }
                }
            }
        }
    }

    footer: PaperButtonBox {
        PaperButton {
            text: qsTr("Close")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
