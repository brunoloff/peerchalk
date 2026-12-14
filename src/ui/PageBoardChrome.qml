import QtQuick

// The column ruler of a page board and the dialogs its headings and subheadings ask with.
Item {
    id: chrome

    required property BoardCanvas canvas
    // Where the ruler ends: the board opens below it.
    readonly property real rulerBottom: ruler.y + ruler.height
    required property string boardId
    property bool phone: false // the phone layout has its own column tabs instead of the ruler
    // Where an imported PDF goes: before this column, or "" for the end.
    property string importBefore
    property bool inBrowser: Qt.platform.os === "wasm"

    signal reported(string message)

    function importPdf(before: string) {
        chrome.importBefore = before;
        if (chrome.inBrowser) { // files have no paths there: the library reads the one picked
            Library.pickPdf(chrome.boardId, before);
            return;
        }
        const picker = chrome.pdfPicker();
        if (picker !== null)
            picker.choose();
    }

    // Untyped: NativePdfFile does not exist in the browser build.
    function pdfPicker(): var {
        return pdfFiles.item;
    }

    // One page goes at once (undo brings it back); several ask first.
    function deleteChosenPages() {
        const count = chrome.canvas.selectedPages.length;
        if (count === 1) {
            chrome.canvas.removeSelectedPages();
            return;
        }
        deletePagesDialog.message = qsTr("Delete %1 pages and what is written on them?").arg(count);
        deletePagesDialog.open();
    }

    function renameHeading(columnId: string, title: string) {
        headingDialog.columnId = columnId;
        headingDialog.ask(title);
    }

    function renameSubheading(columnId: string, itemId: string, text: string) {
        subheadingDialog.columnId = columnId;
        subheadingDialog.itemId = itemId;
        subheadingDialog.adding = false;
        subheadingDialog.title = qsTr("Rename subheading");
        subheadingDialog.acceptText = qsTr("Save");
        subheadingDialog.ask(text);
    }

    function exportColumn(columnId: string, title: string) {
        const column = chrome.canvas.pageColumns.find(entry => entry.columnId === columnId);
        const current = chrome.canvas.currentPage;
        exportDialog.ask(columnId, title, column?.pages ?? 1,
                         current.columnId === columnId ? current.number : 1);
    }

    function addSubheading(columnId: string, before: string) {
        subheadingDialog.columnId = columnId;
        subheadingDialog.itemId = before;
        subheadingDialog.adding = true;
        subheadingDialog.title = qsTr("New subheading");
        subheadingDialog.acceptText = qsTr("Add");
        subheadingDialog.ask("");
    }

    // The desk fades out under the ruler, so pages slide under it rather than meeting an edge.
    Rectangle {
        visible: !chrome.phone
        width: parent.width
        height: chrome.rulerBottom + 40
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Theme.desk
            }
            GradientStop {
                position: (chrome.rulerBottom) / (chrome.rulerBottom + 40)
                color: Theme.desk
            }
            GradientStop {
                position: 1
                color: Qt.rgba(0.925, 0.918, 0.894, 0)
            }
        }
    }

    // Pinned below the board's title, in step with the columns.
    ColumnRuler {
        id: ruler

        objectName: "columnRuler"
        visible: !chrome.phone
        anchors.left: parent.left
        anchors.right: parent.right
        y: Theme.gap + 60
        canvas: chrome.canvas
        onRenameRequested: (columnId, title) => chrome.renameHeading(columnId, title)
        onImportRequested: before => chrome.importPdf(before)
        onExportRequested: (columnId, title) => chrome.exportColumn(columnId, title)
        onDeleteRequested: (columnId, title) => {
            deleteDialog.columnId = columnId;
            deleteDialog.message = title.length > 0
                ? qsTr("Delete the column “%1” with all its pages and what is written on them?").arg(title)
                : qsTr("Delete this column with all its pages and what is written on them?");
            deleteDialog.open();
        }
    }

    ExportPagesDialog {
        id: exportDialog

        onChosen: (columnId, title, first, last) =>
                  columnExport.start(title.length > 0 ? title : qsTr("Column"), columnId, first, last)
    }

    PdfExportFlow {
        id: columnExport

        canvas: chrome.canvas
        onReported: message => chrome.reported(message)
    }

    // Untyped: NativePdfFile does not exist in the browser build.
    Loader {
        id: pdfFiles

        source: chrome.inBrowser ? "" : "NativePdfFile.qml"
    }

    Connections {
        target: Library

        function onPdfAdded(boardId: string) {
            if (boardId === chrome.boardId)
                chrome.reported(qsTr("PDF added as a new column"));
        }
    }

    Connections {
        target: pdfFiles.item
        ignoreUnknownSignals: true

        function onChosen(file: url) {
            if (Library.importPdf(chrome.boardId, file, chrome.importBefore))
                chrome.reported(qsTr("PDF added as a new column"));
        }
    }

    TextInputDialog {
        id: headingDialog

        property string columnId

        objectName: "headingDialog"
        title: qsTr("Rename heading")
        placeholder: qsTr("Heading")
        onSubmitted: text => chrome.canvas.setColumnTitle(columnId, text)
    }

    TextInputDialog {
        id: subheadingDialog

        property string columnId
        property string itemId // the subheading, or when adding the item it goes before
        property bool adding

        placeholder: qsTr("Subheading")
        onSubmitted: text => {
            if (adding)
                chrome.canvas.addSubheading(columnId, itemId, text);
            else
                chrome.canvas.setSubheadingText(columnId, itemId, text);
        }
    }

    PageSelectionBar {
        objectName: "pageSelectionBar"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        canvas: chrome.canvas
        onDeleteRequested: chrome.deleteChosenPages()
    }

    Shortcut {
        sequences: ["Delete", "Backspace"]
        enabled: chrome.visible && chrome.canvas.selectedPages.length > 0
        onActivated: chrome.deleteChosenPages()
    }

    Shortcut {
        sequence: "Escape"
        enabled: chrome.visible && chrome.canvas.selectedPages.length > 0
        onActivated: chrome.canvas.clearPageSelection()
    }

    ConfirmDialog {
        id: deletePagesDialog

        objectName: "deletePagesDialog"
        title: qsTr("Delete pages")
        confirmText: qsTr("Delete pages")
        onConfirmed: chrome.canvas.removeSelectedPages()
    }

    ConfirmDialog {
        id: deleteDialog

        property string columnId

        title: qsTr("Delete column")
        message: ""
        confirmText: qsTr("Delete column")
        onConfirmed: chrome.canvas.removeColumn(columnId)
    }
}
