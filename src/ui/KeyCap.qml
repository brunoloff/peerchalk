import QtQuick
import QtQuick.Controls

// A key of the keyboard, as the help overlay shows it.
Rectangle {
    id: cap

    required property string key

    implicitWidth: Math.max(22, label.implicitWidth + 12)
    implicitHeight: 22
    radius: 5
    color: Qt.rgba(1, 1, 1, 0.12)
    border.color: Qt.rgba(1, 1, 1, 0.55)
    border.width: 1

    Label {
        id: label

        anchors.centerIn: parent
        text: cap.key
        font.family: Theme.monoFont
        font.pixelSize: 12
        font.weight: Font.DemiBold
        color: "white"
    }
}
