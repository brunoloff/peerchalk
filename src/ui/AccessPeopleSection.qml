pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The people of a project or board with their roles, then the people you know who could be
// added. Removing someone and handing over the admin role ask first.
ColumnLayout {
    id: section

    required property string itemId
    required property bool board
    required property string myRole
    required property var people
    readonly property var holders: people.filter(entry => entry.role !== "none")
    readonly property var others: people.filter(entry => entry.role === "none")
    readonly property bool canManage: myRole === "owner" || myRole === "admin"

    signal changed()

    function setRole(key: string, role: string) {
        if (section.board)
            Library.setBoardRole(section.itemId, key, role);
        else
            Library.setProjectRole(section.itemId, key, role);
        section.changed();
    }

    function makeAdmin(key: string) {
        if (section.board)
            Library.transferBoardAdmin(section.itemId, key);
        else
            Library.transferProjectAdmin(section.itemId, key);
        section.changed();
    }

    spacing: 12

    SectionLabel {
        text: qsTr("People")
    }

    Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: section.myRole === "admin" ? qsTr("You are the admin: you choose who are members and owners, and can hand the admin role to someone else.")
            : section.myRole === "owner" ? qsTr("You are an owner: you can add and remove members.")
            : qsTr("Only owners and the admin change who has access.")
    }

    Repeater {
        model: section.holders

        delegate: PersonRoleRow {
            myRole: section.myRole
            onRoleRequested: (key, role) => section.setRole(key, role)
            onAdminRequested: (key, name) => {
                adminDialog.personKey = key;
                adminDialog.message = qsTr("Make %1 the admin? You become an owner, and only %1 can give the admin role back.").arg(name);
                adminDialog.open();
            }
            onRemoveRequested: (key, name) => {
                removeDialog.personKey = key;
                removeDialog.message = section.board
                    ? qsTr("Remove %1's access to this board? They can come back only if an owner adds them again.").arg(name)
                    : qsTr("Remove %1 from this project? They lose its boards unless they were added to a board on its own.").arg(name);
                removeDialog.open();
            }
        }
    }

    SectionLabel {
        Layout.topMargin: 8
        visible: section.canManage && section.others.length > 0
        text: qsTr("People you know")
    }

    Label {
        Layout.fillWidth: true
        visible: section.canManage && section.others.length > 0
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: qsTr("Add someone from your known people directly, without an invite. They join as a member.")
    }

    Repeater {
        model: section.canManage ? section.others : []

        delegate: PersonRoleRow {
            myRole: section.myRole
            onRoleRequested: (key, role) => section.setRole(key, role)
        }
    }

    ConfirmDialog {
        id: removeDialog

        property string personKey

        objectName: "removeAccessDialog"
        title: qsTr("Remove access")
        confirmText: qsTr("Remove")
        onConfirmed: section.setRole(personKey, "none")
    }

    ConfirmDialog {
        id: adminDialog

        property string personKey

        objectName: "makeAdminDialog"
        title: qsTr("Hand over the admin role")
        confirmText: qsTr("Make admin")
        onConfirmed: section.makeAdmin(personKey)
    }
}
