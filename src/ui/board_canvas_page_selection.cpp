// Choosing several pages of a page board on BoardCanvas, to move or delete them together.
#include "ui/board_canvas.hpp"

#include "board/board_pages.hpp"
#include "ui/scene_nodes.hpp"

#include <QSGNode>

#include <algorithm>
#include <map>

namespace peerchalk {
namespace {

// The pages of the column holding both ids, from one to the other; empty when they are in
// different columns.
std::vector<std::string> pagesBetween(const std::vector<ColumnSpec> &columns,
                                      const std::string &from, const std::string &to) {
    for (const ColumnSpec &column : columns) {
        const auto first = std::ranges::find(column.items, from, &ColumnItem::id);
        const auto last = std::ranges::find(column.items, to, &ColumnItem::id);
        if (first == column.items.end() || last == column.items.end())
            continue;
        std::vector<std::string> ids;
        for (auto it = std::min(first, last); it <= std::max(first, last); ++it)
            if (it->kind == ColumnItemKind::Page)
                ids.push_back(it->id);
        return ids;
    }
    return {};
}

// The chosen pages that still exist, by column.
std::map<std::string, std::set<std::string>> byColumn(const std::vector<ColumnSpec> &columns,
                                                      const std::set<std::string> &chosen) {
    std::map<std::string, std::set<std::string>> result;
    for (const ColumnSpec &column : columns)
        for (const ColumnItem &item : column.items)
            if (item.kind == ColumnItemKind::Page && chosen.contains(item.id))
                result[column.id].insert(item.id);
    return result;
}

} // namespace

QStringList BoardCanvas::selectedPages() const {
    QStringList ids;
    for (const std::string &id : selectedPages_)
        ids.append(QString::fromStdString(id));
    return ids;
}

void BoardCanvas::selectPage(const QString &pageId, bool range) {
    const std::string id = pageId.toStdString();
    if (readOnly_ || !pageBoard_ || !pageMap_.page(id))
        return;
    const std::vector<std::string> span =
        range ? pagesBetween(board().pages().columns(), lastSelectedPage_, id)
              : std::vector<std::string>();
    if (!span.empty())
        selectedPages_.insert(span.begin(), span.end());
    else if (!selectedPages_.erase(id))
        selectedPages_.insert(id);
    lastSelectedPage_ = id;
    emit selectedPagesChanged();
    update();
}

void BoardCanvas::clearPageSelection() {
    if (selectedPages_.empty())
        return;
    selectedPages_.clear();
    lastSelectedPage_.clear();
    emit selectedPagesChanged();
    update();
}

void BoardCanvas::moveSelectedPages(bool up) {
    if (readOnly_ || !pageBoard_ || selectedPages_.empty())
        return;
    pointerCancelled();
    bool moved = false;
    for (const auto &[column, ids] : byColumn(board().pages().columns(), selectedPages_))
        moved = editableBoard().pages().shiftItems(column, ids, up) || moved;
    if (moved)
        strokesUpdated(); // the layout is needed now; the document's notification follows
}

void BoardCanvas::removeSelectedPages() {
    if (readOnly_ || !pageBoard_ || selectedPages_.empty())
        return;
    pointerCancelled();
    for (const auto &[column, ids] : byColumn(board().pages().columns(), selectedPages_))
        editableBoard().pages().removeItems(column, ids);
    strokesUpdated();
}

// Pages that are gone, here or through a peer, leave the selection.
void BoardCanvas::pruneSelectedPages() {
    const std::size_t before = selectedPages_.size();
    std::erase_if(selectedPages_, [&](const std::string &id) { return !pageMap_.page(id); });
    if (selectedPages_.size() != before)
        emit selectedPagesChanged();
}

void BoardCanvas::appendSelectedPageOutlines(QSGNode *parent) const {
    const float px = 1.0F / viewport_.scale();
    for (const std::string &id : selectedPages_) {
        const std::optional<PlacedPage> page = pageMap_.page(id);
        if (!page)
            continue;
        const Bounds &b = page->bounds;
        parent->appendChildNode(createOutlineNode(
            {b.left - 3.0F * px, b.top - 3.0F * px, b.right + 3.0F * px, b.bottom + 3.0F * px},
            3.0F * px, QColor(0x2F, 0x5B, 0xEA)));
    }
}

} // namespace peerchalk
