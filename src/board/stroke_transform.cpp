#include "board/stroke_transform.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace peerchalk {

Bounds Affine::apply(const Bounds &bounds) const {
    const Point a = apply(Point{bounds.left, bounds.top});
    const Point b = apply(Point{bounds.right, bounds.bottom});
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x), std::max(a.y, b.y)};
}

float Affine::widthFactor() const { return std::min(std::abs(sx), std::abs(sy)); }

Affine affineBetween(const Bounds &from, const Bounds &to) {
    if (!(from.width() > 0.0F) || !(from.height() > 0.0F))
        throw std::invalid_argument("Cannot scale from an area without width or height");
    const float sx = to.width() / from.width();
    const float sy = to.height() / from.height();
    return {sx, sy, to.left - from.left * sx, to.top - from.top * sy};
}

Stroke transformed(const Stroke &stroke, const Affine &affine) {
    Stroke result(stroke.argb(),
                  std::max(minimumStrokeWidth, stroke.width() * affine.widthFactor()),
                  stroke.kind());
    for (const StrokePoint &point : stroke.points()) {
        const Point moved = affine.apply(Point{point.x, point.y});
        result.addPoint({moved.x, moved.y, point.pressure});
    }
    return result;
}

Stroke recolored(const Stroke &stroke, std::uint32_t argb) {
    Stroke result(argb, stroke.width(), stroke.kind());
    for (const StrokePoint &point : stroke.points())
        result.addPoint(point);
    return result;
}

} // namespace peerchalk
