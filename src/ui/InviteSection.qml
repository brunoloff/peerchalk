import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// For owners: the private invite to a project or board, copied to send to someone.
ColumnLayout {
    id: section

    required property string itemId
    required property bool board
    property bool copied: false

    spacing: 8
    onItemIdChanged: copied = false

    SectionLabel {
        text: qsTr("Invite")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.muted
            font.pixelSize: 13
            text: qsTr("Send the invite privately. When someone opens it, they appear under Asking to join for you or another owner to approve.")
        }

        PaperButton {
            objectName: "copyInvite"
            primary: true
            text: section.copied ? qsTr("Copied") : qsTr("Copy invite")
            onClicked: {
                Library.copyToClipboard(section.board ? Library.boardInvite(section.itemId)
                                                      : Library.projectInvite(section.itemId));
                section.copied = true;
            }
        }
    }
}
