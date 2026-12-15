#pragma once

#include "board/picture.hpp"
#include "board/stroke_transform.hpp"

#include <QPointF>
#include <QRectF>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace peerchalk {

// What a drag on a selection's frame does: move it, or pull one of its corners or sides.
enum class SelectionHandle {
    None,
    Move,
    TopLeft,
    Top,
    TopRight,
    Right,
    BottomRight,
    Bottom,
    BottomLeft,
    Left
};

// The strokes and pictures chosen with the selection tool, as they are in the board: on a
// page board they are all on one page, in its coordinates. `live` is what the drag in
// progress does to them; it is written to the board when the drag ends.
struct CanvasSelection {
    std::string page;
    std::vector<std::size_t> indices; // of the strokes, ascending
    std::vector<Stroke> strokes;      // the strokes at those indices
    std::vector<Picture> pictures;
    Affine live;

    [[nodiscard]] bool empty() const { return indices.empty() && pictures.empty(); }
    // The area the chosen things cover, before `live`; nullopt when nothing is chosen.
    [[nodiscard]] std::optional<Bounds> bounds() const;
    [[nodiscard]] bool holdsPicture(const std::string &id) const;
};

// The area strokes and pictures cover together; nullopt when there are none.
[[nodiscard]] std::optional<Bounds> boundsOf(const std::vector<Stroke> &strokes,
                                             const std::vector<Picture> &pictures);
// A picture's frame after the affine, kept within the sizes pictures may have.
[[nodiscard]] Bounds pictureFrame(const Picture &picture, const Affine &affine);

// Sides shorter than this on screen have no handle in their middle: it would crowd the corners.
inline constexpr qreal minSideForHandle = 44.0;

// The handle of a frame on screen at a position: a corner or the middle of a side within
// reach, Move elsewhere inside, None outside or for an empty frame.
[[nodiscard]] SelectionHandle handleAt(const QRectF &frame, QPointF position, qreal reach);
// Where a handle sits on a frame: its corner, or the middle of its side.
[[nodiscard]] Point handlePoint(const Bounds &frame, SelectionHandle handle);
// The frame after its handle was dragged to pointer. Corners keep the proportions, sides
// stretch one way; nothing turns inside out or gets smaller than minSize.
[[nodiscard]] Bounds dragged(const Bounds &start, SelectionHandle handle, Point pointer,
                             float minSize);
// The strokes without those at the given ascending indices.
[[nodiscard]] std::vector<Stroke> without(const std::vector<Stroke> &strokes,
                                          const std::vector<std::size_t> &indices);
[[nodiscard]] bool sameStroke(const Stroke &a, const Stroke &b);
[[nodiscard]] bool within(const Bounds &inner, const Bounds &outer);
[[nodiscard]] bool overlap(const Bounds &a, const Bounds &b);
// Whether any part of the stroke's line, as wide as it is drawn, lies in the area.
[[nodiscard]] bool touches(const Stroke &stroke, const Bounds &area);

} // namespace peerchalk
