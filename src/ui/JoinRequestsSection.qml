pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// For owners: who is online with this project's or board's invite and asking to join, each
// with an Approve button. Hidden while no one is asking.
ColumnLayout {
    id: section

    required property string itemId
    required property bool board
    property var requests: []

    signal changed()

    function refresh() {
        section.requests = section.itemId.length > 0 ? Network.joinRequests(section.itemId) : [];
    }

    function approve(key: string, name: string) {
        if (section.board)
            Library.admitToBoard(section.itemId, key, name);
        else
            Library.admitToProject(section.itemId, key, name);
        section.refresh();
        section.changed();
    }

    visible: requests.length > 0
    spacing: 10
    onItemIdChanged: refresh()

    Connections {
        target: Network

        function onRequestsChanged() {
            section.refresh();
        }
    }

    SectionLabel {
        text: qsTr("Asking to join")
    }

    Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.muted
        font.pixelSize: 13
        text: qsTr("Anyone with the invite can ask. To be sure it is really them, compare the fingerprint with the one in their Settings → People.")
    }

    Repeater {
        model: section.requests

        delegate: RowLayout {
            id: request

            required property var modelData

            Layout.fillWidth: true
            spacing: 12

            Avatar {
                name: request.modelData.name
                size: 34
                color: Theme.personColors[Format.keyColorIndex(request.modelData.key, Theme.personColors.length)]
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    font.weight: Font.DemiBold
                    color: Theme.ink
                    text: request.modelData.name
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WrapAnywhere
                    text: request.modelData.fingerprint
                    font.family: Theme.monoFont
                    font.pixelSize: 12
                    color: Theme.muted
                }
            }

            PaperButton {
                text: qsTr("Approve")
                primary: true
                onClicked: section.approve(request.modelData.key, request.modelData.name)
            }
        }
    }
}
