import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One person in the access settings: who they are, and four role buttons (member, owner,
// admin, remove) with their current role highlighted. Buttons `myRole` does not allow are
// dimmed. Someone without access instead gets an Add button. A Repeater delegate over
// Library.projectPeople / boardPeople entries.
RowLayout {
    id: row

    required property var modelData
    required property string myRole
    readonly property string role: modelData.role
    readonly property string name: modelData.name
    // Members only through a project holding the board: removing them is the project's call.
    readonly property bool throughProject: (modelData.via ?? "").length > 0
    readonly property bool isAdmin: myRole === "admin"
    // Owners manage plain members only; the admin manages everyone but themself.
    readonly property bool manageable: !modelData.you && role !== "admin"
        && (isAdmin || (myRole === "owner" && (role === "member" || role === "none")))
    readonly property var roleLabels: ({
        "admin": qsTr("Admin"),
        "owner": qsTr("Owner"),
        "member": qsTr("Member"),
        "none": qsTr("No access")
    })

    signal roleRequested(string key, string role)
    signal adminRequested(string key, string name)
    signal removeRequested(string key, string name)

    function subtitle(): string {
        const how = row.throughProject ? qsTr("Member through “%1”").arg(row.modelData.via)
                                       : row.roleLabels[row.role];
        return how + " · " + row.modelData.fingerprint.slice(0, 14) + " …";
    }

    Layout.fillWidth: true
    spacing: 12

    Avatar {
        name: row.name
        size: 34
        color: Theme.personColors[Format.keyColorIndex(row.modelData.key, Theme.personColors.length)]
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 0

        Label {
            Layout.fillWidth: true
            elide: Text.ElideRight
            color: Theme.ink
            font.weight: Font.DemiBold
            text: row.name + (row.modelData.you ? qsTr(" (you)") : "")
        }

        Label {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: row.subtitle()
            font.pixelSize: 12
            color: Theme.muted
        }
    }

    PaperButton {
        objectName: "addPerson"
        visible: row.role === "none"
        enabled: row.manageable
        text: qsTr("Add")
        onClicked: row.roleRequested(row.modelData.key, "member")
    }

    Rectangle { // the role buttons, as one segmented control
        visible: row.role !== "none"
        implicitWidth: roles.implicitWidth + 6
        implicitHeight: roles.implicitHeight + 6
        radius: Theme.controlRadius + 2
        color: Theme.surface
        border.color: Theme.border

        Row {
            id: roles

            anchors.centerIn: parent
            spacing: 2

            RoleButton {
                objectName: "makeMember"
                current: row.role === "member"
                allowed: row.manageable && !current
                iconPath: Icons.member
                text: current ? qsTr("%1 is a member").arg(row.name) : qsTr("Make %1 a member").arg(row.name)
                onChosen: row.roleRequested(row.modelData.key, "member")
            }

            RoleButton {
                objectName: "makeOwner"
                current: row.role === "owner"
                allowed: row.manageable && row.isAdmin && !current
                iconPath: Icons.owner
                text: current ? qsTr("%1 is an owner").arg(row.name) : qsTr("Make %1 an owner").arg(row.name)
                onChosen: row.roleRequested(row.modelData.key, "owner")
            }

            RoleButton {
                objectName: "makeAdmin"
                current: row.role === "admin"
                allowed: row.manageable && row.isAdmin && !current
                iconPath: Icons.admin
                text: current ? qsTr("%1 is the admin").arg(row.name) : qsTr("Make %1 the admin").arg(row.name)
                onChosen: row.adminRequested(row.modelData.key, row.name)
            }

            Rectangle { // sets Remove apart from the roles
                width: 1
                height: 22
                anchors.verticalCenter: parent.verticalCenter
                color: Theme.border
            }

            RoleButton {
                objectName: "removeAccess"
                destructive: true
                allowed: row.manageable && !row.throughProject
                iconPath: Icons.removePerson
                text: row.throughProject
                    ? qsTr("%1 has access through “%2”: remove them there").arg(row.name).arg(row.modelData.via)
                    : qsTr("Remove %1's access").arg(row.name)
                onChosen: row.removeRequested(row.modelData.key, row.name)
            }
        }
    }
}
