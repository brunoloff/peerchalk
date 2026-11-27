import QtQuick
import QtQuick.Controls

// One button of a person's role control: an icon, highlighted while it is their role.
// Its text is the accessible name and tooltip. A button your role does not allow stays
// hoverable, so its tooltip still says what it is, but is dimmed and never `chosen`.
AbstractButton {
    id: control

    required property string iconPath
    property bool current: false
    property bool destructive: false
    property bool allowed: true

    signal chosen()

    implicitWidth: 34
    implicitHeight: 32
    hoverEnabled: true
    Accessible.name: text
    onClicked: {
        if (control.allowed)
            control.chosen();
    }
    ToolTip.visible: hovered && text.length > 0
    ToolTip.text: text
    ToolTip.delay: 500

    background: Rectangle {
        radius: Theme.controlRadius
        color: control.current ? Theme.accentSoft : control.hovered && control.allowed ? Theme.hover : "transparent"
        border.width: control.current ? 1 : 0
        border.color: Theme.accent
    }

    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            width: 18
            height: 18
            path: control.iconPath
            color: control.current ? Theme.accent : control.destructive ? Theme.danger : Theme.ink
            // The current role stays bright even though it cannot be chosen again.
            opacity: control.allowed || control.current ? 1 : 0.3
        }
    }
}
