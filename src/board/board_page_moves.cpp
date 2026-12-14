// Moving a page board's items and columns (see BoardPages::moveItem).
#include "board/board_pages_native.hpp"

namespace peerchalk {

using namespace page_yrs;

void BoardPages::moveItem(const std::string &fromColumn, const std::string &itemId,
                          const std::string &toColumn, const std::string &before) {
    if (itemId == before)
        return;
    yundo_manager_stop(native_.undo.get());
    [&] {
        const BoardTransaction txn = native_.write(true);
        const Branch *from = columnItems(native_, txn.get(), fromColumn);
        const Branch *to = columnItems(native_, txn.get(), toColumn);
        const auto index = from && to ? indexOf(from, txn.get(), itemId) : std::nullopt;
        const auto item =
            index ? readItem(mapAt(from, txn.get(), *index), txn.get()) : std::nullopt;
        if (!item)
            return;
        yarray_remove_range(from, txn.get(), *index, 1);
        const std::uint32_t at = indexOf(to, txn.get(), before).value_or(yarray_len(to));
        MapInput map;
        writeItem(map, *item);
        const YInput input = map.build();
        yarray_insert_range(to, txn.get(), at, &input, 1);
    }();
    yundo_manager_stop(native_.undo.get());
}

namespace {

// Takes the item at `from` out and puts it back so that it ends up at `to`.
void moveWithin(const Branch *items, YTransaction *txn, std::uint32_t from, std::uint32_t to) {
    const Branch *kept = mapAt(items, txn, from);
    const std::optional<ColumnItem> item = kept != nullptr ? readItem(kept, txn) : std::nullopt;
    if (!item)
        return; // an entry this version cannot read stays where its writer put it
    yarray_remove_range(items, txn, from, 1);
    MapInput map;
    writeItem(map, *item);
    const YInput input = map.build();
    yarray_insert_range(items, txn, to, &input, 1);
}

// Whether the item at index is one of ids.
bool chosen(const Branch *items, const YTransaction *txn, std::uint32_t index,
            const std::set<std::string> &ids) {
    const Branch *map = mapAt(items, txn, index);
    return map != nullptr && ids.contains(mapString(map, txn, "id"));
}

// Each run of chosen items trades places with the item above it.
bool shiftUp(const Branch *items, YTransaction *txn, const std::set<std::string> &ids) {
    bool moved = false;
    const std::uint32_t length = yarray_len(items);
    for (std::uint32_t i = 1; i < length; ++i) {
        if (!chosen(items, txn, i, ids) || chosen(items, txn, i - 1, ids))
            continue;
        std::uint32_t last = i;
        while (last + 1 < length && chosen(items, txn, last + 1, ids))
            ++last;
        moveWithin(items, txn, i - 1, last);
        moved = true;
        i = last + 1; // the item that moved down is not chosen: nothing more to do before it
    }
    return moved;
}

// Each run of chosen items trades places with the item below it.
bool shiftDown(const Branch *items, YTransaction *txn, const std::set<std::string> &ids) {
    bool moved = false;
    const std::uint32_t length = yarray_len(items);
    for (std::uint32_t i = length; i-- > 0;) {
        if (i + 1 >= length || !chosen(items, txn, i, ids) || chosen(items, txn, i + 1, ids))
            continue;
        std::uint32_t first = i;
        while (first > 0 && chosen(items, txn, first - 1, ids))
            --first;
        moveWithin(items, txn, i + 1, first);
        moved = true;
        i = first;
    }
    return moved;
}

} // namespace

bool BoardPages::shiftItems(const std::string &columnId, const std::set<std::string> &itemIds,
                            bool up) {
    bool moved = false;
    yundo_manager_stop(native_.undo.get());
    {
        const BoardTransaction txn = native_.write(true);
        if (const Branch *items = columnItems(native_, txn.get(), columnId))
            moved = up ? shiftUp(items, txn.get(), itemIds) : shiftDown(items, txn.get(), itemIds);
    }
    yundo_manager_stop(native_.undo.get());
    return moved;
}

void BoardPages::removeItems(const std::string &columnId, const std::set<std::string> &itemIds) {
    yundo_manager_stop(native_.undo.get());
    {
        const BoardTransaction txn = native_.write(true);
        const Branch *items = columnItems(native_, txn.get(), columnId);
        for (std::uint32_t i = items ? yarray_len(items) : 0; i-- > 0;) {
            if (!chosen(items, txn.get(), i, itemIds))
                continue;
            removePageContent(native_, txn.get(),
                              mapString(mapAt(items, txn.get(), i), txn.get(), "id"));
            yarray_remove_range(items, txn.get(), i, 1);
        }
    }
    yundo_manager_stop(native_.undo.get());
}

void BoardPages::moveColumn(const std::string &columnId, const std::string &before) {
    if (columnId == before)
        return;
    yundo_manager_stop(native_.undo.get());
    [&] {
        const BoardTransaction txn = native_.write(true);
        const auto index = indexOf(native_.columns, txn.get(), columnId);
        const auto column =
            index ? readColumn(mapAt(native_.columns, txn.get(), *index), txn.get()) : std::nullopt;
        if (!column)
            return;
        yarray_remove_range(native_.columns, txn.get(), *index, 1);
        const std::uint32_t at =
            indexOf(native_.columns, txn.get(), before).value_or(yarray_len(native_.columns));
        insertColumnSpec(native_, txn.get(), at, *column);
    }();
    yundo_manager_stop(native_.undo.get());
}

} // namespace peerchalk
