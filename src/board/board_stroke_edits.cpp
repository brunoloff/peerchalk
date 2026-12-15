// Changing strokes that are already on the board, for the selection tool: Yrs has no way to
// change an array entry, so a stroke is replaced by removing it and inserting the new one
// in its place. Pasted strokes are added here too, several in one undo step.
#include "board/board_native.hpp"
#include "board/board_pages.hpp"
#include "board/stroke_codec.hpp"

#include <algorithm>

namespace peerchalk {
namespace {

void replaceAt(const Branch *array, YTransaction *txn, std::uint32_t index, const Stroke &stroke) {
    const Bytes encoded = encodeStroke(stroke);
    const YInput input =
        yinput_binary(reinterpret_cast<const char *>(encoded.data()), checkedLength(encoded));
    yarray_remove_range(array, txn, index, 1);
    yarray_insert_range(array, txn, index, &input, 1);
}

void replaceIn(const Branch *array, YTransaction *txn, const StrokeChanges &changes) {
    const std::uint32_t length = yarray_len(array);
    for (const auto &[index, stroke] : changes)
        if (index < length)
            replaceAt(array, txn, static_cast<std::uint32_t>(index), stroke);
}

void removeFrom(const Branch *array, YTransaction *txn, std::vector<std::size_t> indices) {
    std::ranges::sort(indices, std::greater<>()); // from the end, so earlier indices stay valid
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
    const std::uint32_t length = yarray_len(array);
    for (const std::size_t index : indices)
        if (index < length)
            yarray_remove_range(array, txn, static_cast<std::uint32_t>(index), 1);
}

void appendTo(const Branch *array, YTransaction *txn, const std::vector<Stroke> &strokes) {
    for (const Stroke &stroke : strokes) {
        const Bytes encoded = encodeStroke(stroke);
        const YInput input =
            yinput_binary(reinterpret_cast<const char *>(encoded.data()), checkedLength(encoded));
        yarray_insert_range(array, txn, yarray_len(array), &input, 1);
    }
}

const Branch *pageArray(const Board::Native &native, const YTransaction *txn,
                        const std::string &pageId) {
    const Output value(ymap_get(native.pageStrokes, txn, pageId.c_str()), youtput_destroy);
    return value && value->tag == Y_ARRAY ? youtput_read_yarray(value.get()) : nullptr;
}

} // namespace

void Board::replaceStrokes(const StrokeChanges &changes) {
    const BoardTransaction txn = native_->write(true);
    replaceIn(native_->strokes, txn.get(), changes);
}

void Board::removeStrokes(const std::vector<std::size_t> &indices) {
    const BoardTransaction txn = native_->write(true);
    removeFrom(native_->strokes, txn.get(), indices);
}

void Board::addStrokes(const std::vector<Stroke> &strokes) {
    const BoardTransaction txn = native_->write(true);
    appendTo(native_->strokes, txn.get(), strokes);
}

void BoardPages::addStrokes(const std::string &pageId, const std::vector<Stroke> &strokes) {
    const BoardTransaction txn = native_.write(true);
    if (const Branch *array = pageArray(native_, txn.get(), pageId))
        appendTo(array, txn.get(), strokes);
}

void BoardPages::replaceStrokes(const std::string &pageId, const StrokeChanges &changes) {
    const BoardTransaction txn = native_.write(true);
    if (const Branch *array = pageArray(native_, txn.get(), pageId))
        replaceIn(array, txn.get(), changes);
}

void BoardPages::removeStrokes(const std::string &pageId, const std::vector<std::size_t> &indices) {
    const BoardTransaction txn = native_.write(true);
    if (const Branch *array = pageArray(native_, txn.get(), pageId))
        removeFrom(array, txn.get(), indices);
}

} // namespace peerchalk
