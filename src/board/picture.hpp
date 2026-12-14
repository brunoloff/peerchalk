#pragma once

#include "board/geometry.hpp"

#include <string>

namespace peerchalk {

// A picture on the board, under the strokes. Its image is a blob, named by its hash, that
// travels beside the document like a page board's PDFs.
struct Picture {
    static constexpr float minSize = 8.0F;
    static constexpr float maxSize = 20000.0F;

    std::string id;   // unique, chosen by whoever adds the picture
    std::string page; // on page boards, the page it is on; x and y are then page coordinates
    std::string blob; // the image file's hash (see BlobStore)
    float x{0.0F};
    float y{0.0F};
    float width{0.0F};
    float height{0.0F};
    double order{0.0}; // later pictures lie over earlier ones

    [[nodiscard]] Bounds bounds() const { return {x, y, x + width, y + height}; }
};

} // namespace peerchalk
