#include "ui/canvas_selection.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace peerchalk {
namespace {

using Handle = SelectionHandle;

bool onLeft(Handle handle) {
    return handle == Handle::TopLeft || handle == Handle::Left || handle == Handle::BottomLeft;
}

bool onRight(Handle handle) {
    return handle == Handle::TopRight || handle == Handle::Right || handle == Handle::BottomRight;
}

bool onTop(Handle handle) {
    return handle == Handle::TopLeft || handle == Handle::Top || handle == Handle::TopRight;
}

bool onBottom(Handle handle) {
    return handle == Handle::BottomLeft || handle == Handle::Bottom ||
           handle == Handle::BottomRight;
}

// A corner pulled to pointer: the opposite corner stays, and the frame grows by the larger
// of the two factors the pointer asks for, so that it follows the pointer's main direction.
Bounds cornerDragged(const Bounds &start, Handle handle, Point pointer, float minSize) {
    const bool left = onLeft(handle);
    const bool top = onTop(handle);
    const Point anchor{left ? start.right : start.left, top ? start.bottom : start.top};
    const float fx = (left ? anchor.x - pointer.x : pointer.x - anchor.x) / start.width();
    const float fy = (top ? anchor.y - pointer.y : pointer.y - anchor.y) / start.height();
    const float least = std::min(1.0F, minSize / std::min(start.width(), start.height()));
    const float factor = std::max({fx, fy, least});
    const float width = start.width() * factor;
    const float height = start.height() * factor;
    return {left ? anchor.x - width : anchor.x, top ? anchor.y - height : anchor.y,
            left ? anchor.x : anchor.x + width, top ? anchor.y : anchor.y + height};
}

} // namespace

std::optional<Bounds> CanvasSelection::bounds() const { return boundsOf(strokes, pictures); }

std::optional<Bounds> boundsOf(const std::vector<Stroke> &strokes,
                               const std::vector<Picture> &pictures) {
    std::optional<Bounds> result;
    for (const Stroke &stroke : strokes) {
        if (const std::optional<Bounds> own = stroke.bounds())
            result = result ? unite(*result, *own) : *own;
    }
    for (const Picture &picture : pictures)
        result = result ? unite(*result, picture.bounds()) : picture.bounds();
    return result;
}

Bounds pictureFrame(const Picture &picture, const Affine &affine) {
    Bounds frame = affine.apply(picture.bounds());
    frame.right = frame.left + std::clamp(frame.width(), Picture::minSize, Picture::maxSize);
    frame.bottom = frame.top + std::clamp(frame.height(), Picture::minSize, Picture::maxSize);
    return frame;
}

bool CanvasSelection::holdsPicture(const std::string &id) const {
    return std::ranges::find(pictures, id, &Picture::id) != pictures.end();
}

SelectionHandle handleAt(const QRectF &frame, QPointF position, qreal reach) {
    if (frame.isNull())
        return Handle::None;
    const qreal midX = frame.center().x();
    const qreal midY = frame.center().y();
    const std::array<std::pair<Handle, QPointF>, 8> spots{{
        {Handle::TopLeft, frame.topLeft()},
        {Handle::TopRight, frame.topRight()},
        {Handle::BottomRight, frame.bottomRight()},
        {Handle::BottomLeft, frame.bottomLeft()},
        {Handle::Top, {midX, frame.top()}},
        {Handle::Right, {frame.right(), midY}},
        {Handle::Bottom, {midX, frame.bottom()}},
        {Handle::Left, {frame.left(), midY}},
    }};
    for (const auto &[handle, spot] : spots) {
        const bool tooShort = ((handle == Handle::Top || handle == Handle::Bottom) &&
                               frame.width() < minSideForHandle) ||
                              ((handle == Handle::Left || handle == Handle::Right) &&
                               frame.height() < minSideForHandle);
        if (!tooShort && std::abs(position.x() - spot.x()) <= reach &&
            std::abs(position.y() - spot.y()) <= reach)
            return handle;
    }
    return frame.contains(position) ? Handle::Move : Handle::None;
}

Point handlePoint(const Bounds &frame, SelectionHandle handle) {
    const float x = onLeft(handle)    ? frame.left
                    : onRight(handle) ? frame.right
                                      : (frame.left + frame.right) / 2.0F;
    const float y = onTop(handle)      ? frame.top
                    : onBottom(handle) ? frame.bottom
                                       : (frame.top + frame.bottom) / 2.0F;
    return {x, y};
}

Bounds dragged(const Bounds &start, SelectionHandle handle, Point pointer, float minSize) {
    const bool horizontal = onLeft(handle) || onRight(handle);
    const bool vertical = onTop(handle) || onBottom(handle);
    if (horizontal && vertical)
        return cornerDragged(start, handle, pointer, minSize);
    const float minWidth = std::min(minSize, start.width());
    const float minHeight = std::min(minSize, start.height());
    Bounds result = start;
    if (onLeft(handle))
        result.left = std::min(pointer.x, start.right - minWidth);
    if (onRight(handle))
        result.right = std::max(pointer.x, start.left + minWidth);
    if (onTop(handle))
        result.top = std::min(pointer.y, start.bottom - minHeight);
    if (onBottom(handle))
        result.bottom = std::max(pointer.y, start.top + minHeight);
    return result;
}

std::vector<Stroke> without(const std::vector<Stroke> &strokes,
                            const std::vector<std::size_t> &indices) {
    std::vector<Stroke> kept;
    kept.reserve(strokes.size());
    auto skip = indices.begin();
    for (std::size_t i = 0; i < strokes.size(); ++i) {
        if (skip != indices.end() && *skip == i)
            ++skip;
        else
            kept.push_back(strokes[i]);
    }
    return kept;
}

bool sameStroke(const Stroke &a, const Stroke &b) {
    const auto samePoint = [](const StrokePoint &p, const StrokePoint &q) {
        return p.x == q.x && p.y == q.y && p.pressure == q.pressure;
    };
    return a.argb() == b.argb() && a.width() == b.width() && a.kind() == b.kind() &&
           std::ranges::equal(a.points(), b.points(), samePoint);
}

bool within(const Bounds &inner, const Bounds &outer) {
    return inner.left >= outer.left && inner.right <= outer.right && inner.top >= outer.top &&
           inner.bottom <= outer.bottom;
}

bool overlap(const Bounds &a, const Bounds &b) {
    return a.left <= b.right && b.left <= a.right && a.top <= b.bottom && b.top <= a.bottom;
}

namespace {

// Narrows the part t0..t1 of a line to where start + t * step lies within low..high;
// false when no part is left.
bool clipped(float start, float step, float low, float high, float &t0, float &t1) {
    if (step == 0.0F)
        return start >= low && start <= high;
    const float a = (low - start) / step;
    const float b = (high - start) / step;
    t0 = std::max(t0, std::min(a, b));
    t1 = std::min(t1, std::max(a, b));
    return t0 <= t1;
}

bool segmentCrosses(const StrokePoint &from, const StrokePoint &to, const Bounds &area) {
    float t0 = 0.0F;
    float t1 = 1.0F;
    return clipped(from.x, to.x - from.x, area.left, area.right, t0, t1) &&
           clipped(from.y, to.y - from.y, area.top, area.bottom, t0, t1);
}

} // namespace

bool touches(const Stroke &stroke, const Bounds &area) {
    const std::optional<Bounds> bounds = stroke.bounds();
    if (!bounds || !overlap(*bounds, area))
        return false;
    const float half = stroke.width() / 2.0F;
    const Bounds reach{area.left - half, area.top - half, area.right + half, area.bottom + half};
    const std::vector<StrokePoint> &points = stroke.points();
    if (points.size() == 1)
        return segmentCrosses(points.front(), points.front(), reach);
    for (std::size_t i = 1; i < points.size(); ++i)
        if (segmentCrosses(points[i - 1], points[i], reach))
            return true;
    return false;
}

} // namespace peerchalk
