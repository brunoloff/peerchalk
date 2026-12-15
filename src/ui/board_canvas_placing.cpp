// Putting what is chosen somewhere else on BoardCanvas: onto another page when it is
// dragged there, and through the clipboard with copy, cut and paste.
#include "ui/board_canvas.hpp"

#include "board/board_pages.hpp"
#include "ui/conversions.hpp"
#include "ui/picture_cache.hpp"
#include "ui/selection_clipboard.hpp"

#include <QUuid>

#include <algorithm>
#include <numeric>

namespace peerchalk {
namespace {

constexpr float pasteStepPx = 16.0F; // between pastes at the same position

// Where a span of the given length goes so that it lies inside low..high when it fits.
float keptInside(float start, float length, float low, float high) {
    return std::clamp(start, low, std::max(low, high - length));
}

} // namespace

// The page a selection lies on after a drag: the one under its middle, or else one it
// still touches, its own first. nullopt when it was dropped beside every page.
std::optional<std::string> BoardCanvas::landingPage(const Affine &live) const {
    const std::optional<Bounds> bounds = selection_.bounds();
    if (selection_.page.empty() || !bounds)
        return selection_.page;
    const Bounds own = live.apply(*bounds);
    const Point origin = originOf(selection_.page);
    const Bounds world{own.left + origin.x, own.top + origin.y, own.right + origin.x,
                       own.bottom + origin.y};
    const Point middle{(world.left + world.right) / 2.0F, (world.top + world.bottom) / 2.0F};
    if (const std::optional<PlacedPage> under = pageMap_.pageAt(middle))
        return under->id;
    const std::vector<PlacedPage> touched = pageMap_.pagesIn(world);
    if (touched.empty())
        return std::nullopt;
    const auto home = std::ranges::find(touched, selection_.page, &PlacedPage::id);
    return home != touched.end() ? home->id : touched.front().id;
}

// Takes what is chosen off its page and puts it, after the drag, on another one. Part of
// the current undo step.
void BoardCanvas::moveSelectionTo(const std::string &page, const Affine &live) {
    const Point from = originOf(selection_.page);
    const Point to = originOf(page);
    Affine placed = live;
    placed.dx += from.x - to.x;
    placed.dy += from.y - to.y;
    std::vector<Stroke> strokes;
    strokes.reserve(selection_.strokes.size());
    for (const Stroke &stroke : selection_.strokes)
        strokes.push_back(transformed(stroke, placed));
    std::vector<std::string> pictures;
    for (const Picture &picture : selection_.pictures) {
        editableBoard().movePicture(picture.id, page, pictureFrame(picture, placed));
        pictures.push_back(picture.id);
    }
    editableBoard().pages().removeStrokes(selection_.page, selection_.indices);
    appendAndChoose(page, strokes, pictures);
}

// Adds strokes at the end of a page (or of an infinite board) and chooses them, with
// pictures that are already there.
void BoardCanvas::appendAndChoose(const std::string &page, const std::vector<Stroke> &strokes,
                                  const std::vector<std::string> &pictures) {
    const std::size_t first = strokesOn(page).size();
    if (page.empty())
        editableBoard().addStrokes(strokes);
    else
        editableBoard().pages().addStrokes(page, strokes);
    std::vector<std::size_t> indices(strokes.size());
    std::iota(indices.begin(), indices.end(), first);
    choose(page, std::move(indices), pictures);
    redrawStrokes();
}

void BoardCanvas::copySelection() {
    if (selection_.empty() || gesture_ != Gesture::None)
        return;
    copyToClipboard({selection_.strokes, selection_.pictures});
}

void BoardCanvas::cutSelection() {
    if (readOnly_ || selection_.empty() || gesture_ != Gesture::None)
        return;
    copySelection();
    deleteSelection();
}

// Where pasted things go: their page, and how to move them so that they lie around a
// position of the item, inside the page or the view when they fit. Pastes at the same
// position step down and to the right, so that each can be seen.
std::optional<std::pair<std::string, Affine>> BoardCanvas::pastePlace(QPointF at,
                                                                      const Bounds &bounds) {
    const Point centre = viewport_.toWorld(toPoint(at));
    Bounds area = viewport_.visibleWorld(static_cast<float>(width()), static_cast<float>(height()));
    std::string page;
    if (pageBoard_) { // the page under the position, or else the one in the middle of the view
        std::optional<PlacedPage> placed = pageMap_.pageAt(centre);
        if (!placed)
            placed = pageMap_.page(currentPageId_.toStdString());
        if (!placed)
            return std::nullopt;
        page = placed->id;
        area = placed->bounds;
    }
    pasteRepeat_ = lastPasteAt_ == at ? pasteRepeat_ + 1 : 0;
    lastPasteAt_ = at;
    const float step = pasteStepPx * static_cast<float>(pasteRepeat_) / viewport_.scale();
    const float left =
        keptInside(centre.x + step - bounds.width() / 2.0F, bounds.width(), area.left, area.right);
    const float top = keptInside(centre.y + step - bounds.height() / 2.0F, bounds.height(),
                                 area.top, area.bottom);
    const Point origin = originOf(page);
    return {{page, {1.0F, 1.0F, left - origin.x - bounds.left, top - origin.y - bounds.top}}};
}

bool BoardCanvas::pasteSelection(QPointF at) {
    std::optional<CopiedSelection> copied = readOnly_ ? std::nullopt : copiedSelection();
    if (!copied)
        return false;
    PictureCache *cache = document_ != nullptr ? document_->pictures() : nullptr;
    // Pictures copied in another PeerChalk may show images this device does not have.
    std::erase_if(copied->pictures, [cache](const Picture &picture) {
        return cache != nullptr && cache->image(QString::fromStdString(picture.blob)).isNull();
    });
    const std::optional<Bounds> bounds = boundsOf(copied->strokes, copied->pictures);
    const auto place = bounds ? pastePlace(at, *bounds) : std::nullopt;
    if (!place)
        return false;
    pointerCancelled();
    std::vector<std::string> ids;
    for (Picture &picture : copied->pictures) {
        picture.id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
        picture.page = place->first;
        picture.x += place->second.dx;
        picture.y += place->second.dy;
        ids.push_back(picture.id);
    }
    for (Stroke &stroke : copied->strokes)
        stroke = transformed(stroke, place->second);
    editableBoard().addPictures(copied->pictures);
    setTool(Tool::Select); // ready to be moved
    appendAndChoose(place->first, copied->strokes, ids);
    editableBoard().endGesture();
    return true;
}

} // namespace peerchalk
