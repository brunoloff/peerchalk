#pragma once

#include "board/geometry.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace peerchalk {

struct StrokePoint {
    float x;
    float y;
    float pressure; // 0 to 1; 1 when the input device has no pressure sensor.
};

// The tool that drew a stroke; it decides how the stroke is rendered.
enum class StrokeKind : std::uint8_t { Pen = 0, Highlighter = 1 };

// How a stroke being drawn stands: still growing, completed, or abandoned.
enum class DraftState : std::uint8_t { Drawing = 0, Finished = 1, Cancelled = 2 };

// A freehand stroke: a polyline with per-point pressure, one colour and a base width.
class Stroke {
  public:
    // Throws std::invalid_argument unless width is finite and positive.
    Stroke(std::uint32_t argb, float width, StrokeKind kind = StrokeKind::Pen);

    // Throws std::invalid_argument for non-finite coordinates or pressure outside [0, 1].
    void addPoint(StrokePoint point);
    // Same checks as addPoint; also throws std::logic_error when the stroke has no points.
    void replaceLastPoint(StrokePoint point);

    [[nodiscard]] StrokeKind kind() const { return kind_; }
    [[nodiscard]] std::uint32_t argb() const { return argb_; }
    [[nodiscard]] float width() const { return width_; }
    [[nodiscard]] const std::vector<StrokePoint> &points() const { return points_; }
    // Bounds of the point centres widened by half the stroke width; empty for no points.
    [[nodiscard]] std::optional<Bounds> bounds() const;

  private:
    StrokeKind kind_;
    std::uint32_t argb_;
    float width_;
    std::vector<StrokePoint> points_;
};

// New strokes for the places (indices) of existing ones.
using StrokeChanges = std::vector<std::pair<std::size_t, Stroke>>;

} // namespace peerchalk
