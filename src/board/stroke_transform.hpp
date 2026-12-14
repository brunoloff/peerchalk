#pragma once

#include "board/stroke.hpp"

namespace peerchalk {

// Scales about the origin, then moves: (x, y) becomes (x * sx + dx, y * sy + dy).
struct Affine {
    float sx{1.0F};
    float sy{1.0F};
    float dx{0.0F};
    float dy{0.0F};

    bool operator==(const Affine &) const = default;
    [[nodiscard]] Point apply(Point point) const { return {point.x * sx + dx, point.y * sy + dy}; }
    [[nodiscard]] Bounds apply(const Bounds &bounds) const;
    // How much strokes thicken: the smaller of the two factors, so that stretching one way
    // keeps the line as it was and shrinking thins it.
    [[nodiscard]] float widthFactor() const;
};

// The affine that takes `from` onto `to`. Throws std::invalid_argument when `from` has no
// width or no height.
[[nodiscard]] Affine affineBetween(const Bounds &from, const Bounds &to);
// The stroke after the affine, its width scaled by widthFactor() (never below minimumWidth).
[[nodiscard]] Stroke transformed(const Stroke &stroke, const Affine &affine);

// The same stroke in another colour.
[[nodiscard]] Stroke recolored(const Stroke &stroke, std::uint32_t argb);

inline constexpr float minimumStrokeWidth = 0.25F;

} // namespace peerchalk
