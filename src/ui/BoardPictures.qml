pragma ComponentBehavior: Bound

import QtQuick

// Putting pictures on a board: chosen from a file, dropped onto the board, or pasted. Paste
// also brings back what was copied with the selection tool.
Item {
    id: pictures

    required property BoardCanvas canvas
    readonly property bool inBrowser: Qt.platform.os === "wasm"
    readonly property point middle: Qt.point(width / 2, height / 2)

    // Asks for a picture file; it lands in the middle of the view.
    function choose() {
        if (pictures.inBrowser) { // files have no paths there: the library reads the one picked
            Library.pickPicture();
            return;
        }
        const picker = pictures.picker();
        if (picker !== null)
            picker.choose();
    }

    // Untyped: NativePictureFile does not exist in the browser build.
    function picker(): var {
        return files.item;
    }

    // Places what Library.addPictureFile and its like return; empty maps are ignored.
    function place(picture: var, at: point) {
        if (picture.blob !== undefined)
            pictures.canvas.placePicture(picture.blob, picture.width, picture.height, at);
    }

    // A selection copied from a board comes first; otherwise the clipboard's picture.
    function paste() {
        if (!pictures.canvas.pasteSelection(pictures.middle))
            pictures.place(Library.pastePicture(), pictures.middle);
    }

    Loader {
        id: files

        source: pictures.inBrowser ? "" : "NativePictureFile.qml"
    }

    Connections {
        target: files.item
        ignoreUnknownSignals: true

        function onChosen(file: url) {
            pictures.place(Library.addPictureFile(file), pictures.middle);
        }
    }

    Connections {
        target: Library
        enabled: pictures.visible

        function onPicturePicked(picture: var) {
            pictures.place(picture, pictures.middle);
        }
    }

    DropArea {
        objectName: "pictureDrop"
        anchors.fill: parent
        enabled: !pictures.canvas.readOnly
        onEntered: drag => drag.accepted = drag.hasUrls
        onDropped: drop => {
            let at = Qt.point(drop.x, drop.y);
            for (const file of drop.urls) {
                pictures.place(Library.addPictureFile(file), at);
                at = Qt.point(at.x + 24, at.y + 24); // several dropped together fan out
            }
            drop.accept();
        }
    }

    Shortcut {
        sequences: [StandardKey.Paste]
        enabled: pictures.visible && !pictures.canvas.readOnly
        onActivated: pictures.paste()
    }
}
