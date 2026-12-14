import QtQuick
import QtQuick.Dialogs

// The system's file dialog for choosing a picture to put on a board. Not part of the
// browser build.
Item {
    id: files

    signal chosen(url file)

    function choose() {
        dialog.open();
    }

    FileDialog {
        id: dialog

        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Pictures (*.png *.jpg *.jpeg *.gif *.webp *.bmp *.svg)")]
        onAccepted: files.chosen(selectedFile)
    }
}
