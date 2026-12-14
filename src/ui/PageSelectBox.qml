import QtQuick
import QtQuick.Controls

// The round box beside a page that chooses it, to move or delete it with others. It shows
// while the pointer is over the page, while pages are chosen, and always on touch screens.
AbstractButton {
    id: box

    required property BoardCanvas canvas
    required property string pageId
    property int number
    property bool shown: false
    readonly property bool chosen: canvas.selectedPages.includes(pageId)

    implicitWidth: 26
    implicitHeight: 26
    visible: chosen || shown || canvas.selectedPages.length > 0
    hoverEnabled: true
    Accessible.name: chosen ? qsTr("Page %1 is chosen").arg(number) : qsTr("Choose page %1").arg(number)
    Accessible.checkable: true
    Accessible.checked: chosen
    ToolTip.visible: hovered
    ToolTip.delay: 600
    ToolTip.text: qsTr("Choose this page to move or delete it · Shift chooses a range")

    background: Rectangle {
        radius: width / 2
        color: box.chosen ? Theme.accent : box.hovered ? Theme.hover : Theme.surface
        border.width: box.chosen ? 0 : 1.5
        border.color: box.hovered ? Theme.accent : Theme.engravedEdge
    }

    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            width: 16
            height: 16
            visible: box.chosen
            path: Icons.check
            lineWidth: 2.5
            color: "white"
        }
    }

    // A tap handler sees Shift; clicked() does not.
    TapHandler {
        id: tap

        acceptedModifiers: Qt.KeyboardModifierMask
        onTapped: box.canvas.selectPage(box.pageId, (tap.point.modifiers & Qt.ShiftModifier) !== 0)
    }
}
