pragma ComponentBehavior: Bound

import QtQuick
import QtQml

// The keyboard shortcuts of a board.
Item {
    id: shortcuts

    required property BoardCanvas canvas

    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: shortcuts.canvas.undo()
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
