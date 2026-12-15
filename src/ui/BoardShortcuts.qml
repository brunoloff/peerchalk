pragma ComponentBehavior: Bound

import QtQuick
import QtQml

// The keyboard shortcuts of a board.
Item {
    id: shortcuts

    required property BoardCanvas canvas
    // While the help overlay shows, Escape is its key.
    property bool suspended: false
    // Something is chosen with the selection tool, and no pages are (their keys come first).
    readonly property bool chosen: !suspended && (canvas.selectionFrame.width > 0 || canvas.selectionFrame.height > 0)
                                   && canvas.selectedPages.length === 0

    signal pictureRequested

    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: shortcuts.canvas.undo()
    }

    Shortcut {
        sequence: "S"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Select
    }

    Shortcut {
        sequence: "I"
        enabled: !shortcuts.canvas.readOnly
        onActivated: shortcuts.pictureRequested()
    }

    Shortcut {
        sequences: [StandardKey.SelectAll]
        onActivated: shortcuts.canvas.selectAll()
    }

    Shortcut {
        sequences: ["Delete", "Backspace"]
        enabled: shortcuts.chosen
        onActivated: shortcuts.canvas.deleteSelection()
    }

    Shortcut {
        sequences: [StandardKey.Copy]
        enabled: shortcuts.chosen
        onActivated: shortcuts.canvas.copySelection()
    }

    Shortcut {
        sequences: [StandardKey.Cut]
        enabled: shortcuts.chosen && !shortcuts.canvas.readOnly
        onActivated: shortcuts.canvas.cutSelection()
    }

    Shortcut {
        sequence: "Escape"
        enabled: shortcuts.chosen
        onActivated: shortcuts.canvas.clearSelection()
    }

    // The arrow keys nudge what is chosen: a pixel, or ten with Shift.
    Instantiator {
        model: [
            { key: "Left", dx: -1, dy: 0 }, { key: "Right", dx: 1, dy: 0 },
            { key: "Up", dx: 0, dy: -1 }, { key: "Down", dx: 0, dy: 1 },
            { key: "Shift+Left", dx: -10, dy: 0 }, { key: "Shift+Right", dx: 10, dy: 0 },
            { key: "Shift+Up", dx: 0, dy: -10 }, { key: "Shift+Down", dx: 0, dy: 10 }
        ]

        delegate: Shortcut {
            required property var modelData

            sequence: modelData.key
            enabled: shortcuts.chosen
            onActivated: shortcuts.canvas.nudgeSelection(modelData.dx, modelData.dy)
        }
    }

    Shortcut {
        sequence: "P"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Pen
    }

    Shortcut {
        sequence: "M"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Highlighter
    }

    Shortcut {
        sequence: "T"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Text
    }

    Shortcut {
        sequence: "E"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Eraser
    }

    Shortcut {
        sequence: "H"
        onActivated: shortcuts.canvas.tool = BoardCanvas.Pan
    }

    Shortcut {
        sequences: [StandardKey.ZoomIn, "Ctrl+="]
        onActivated: shortcuts.canvas.zoomBy(1.25)
    }

    Shortcut {
        sequences: [StandardKey.ZoomOut]
        onActivated: shortcuts.canvas.zoomBy(1 / 1.25)
    }

    Shortcut {
        sequence: "Ctrl+0"
        onActivated: shortcuts.canvas.resetView()
    }

    // 1 to 9 choose the quick colours; with Ctrl they take the current pen colour.
    Instantiator {
        model: 9

        delegate: Shortcut {
            required property int index

            sequence: String(index + 1)
            onActivated: shortcuts.canvas.penColor = Library.quickColors[index]
        }
    }

    Instantiator {
        model: 9

        delegate: Shortcut {
            required property int index

            sequence: "Ctrl+" + (index + 1)
            onActivated: Library.setQuickColor(index + 1, String(shortcuts.canvas.penColor))
        }
    }

    // Pages chosen on a page board.
    Shortcut {
        sequence: "Alt+Up"
        enabled: shortcuts.canvas.selectedPages.length > 0
        onActivated: shortcuts.canvas.moveSelectedPages(true)
    }

    Shortcut {
        sequence: "Alt+Down"
        enabled: shortcuts.canvas.selectedPages.length > 0
        onActivated: shortcuts.canvas.moveSelectedPages(false)
    }

    Shortcut {
        sequence: "Shift+1"
        onActivated: shortcuts.canvas.fitContent()
    }
}
