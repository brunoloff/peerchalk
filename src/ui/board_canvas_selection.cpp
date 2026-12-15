// The selection tool of BoardCanvas: choosing strokes and pictures by clicking them or
// dragging a rectangle around them, then moving, resizing or deleting what is chosen.
#include "ui/board_canvas.hpp"

#include "board/board_pages.hpp"
#include "ui/conversions.hpp"

#include <QCursor>

#include <algorithm>
#include <utility>

namespace peerchalk {
namespace {

constexpr qreal handleReachPx = 11.0;
constexpr float hitRadiusPx = 6.0F;
constexpr float minSelectionPx = 12.0F;
constexpr qreal framePaddingPx = 6.0;
constexpr qreal minFramePx = 30.0;   // a thin line still gets a frame that can be grabbed
constexpr float clickSlackPx = 3.0F; // a press that travels no further is a click

// The frame drawn around an area of the screen: a little larger, and never tiny.
QRectF framed(const QRectF &area) {
    const qreal padX = std::max(framePaddingPx, (minFramePx - area.width()) / 2.0);
    const qreal padY = std::max(framePaddingPx, (minFramePx - area.height()) / 2.0);
    return area.adjusted(-padX, -padY, padX, padY);
}

Qt::CursorShape cursorFor(SelectionHandle handle) {
    using Handle = SelectionHandle;
    switch (handle) {
    case Handle::TopLeft:
    case Handle::BottomRight:
        return Qt::SizeFDiagCursor;
    case Handle::TopRight:
    case Handle::BottomLeft:
        return Qt::SizeBDiagCursor;
    case Handle::Top:
    case Handle::Bottom:
        return Qt::SizeVerCursor;
    case Handle::Left:
    case Handle::Right:
        return Qt::SizeHorCursor;
    case Handle::Move:
        return Qt::SizeAllCursor;
    case Handle::None:
        break;
    }
    return Qt::ArrowCursor;
}

} // namespace

const std::vector<Stroke> &BoardCanvas::strokesOn(const std::string &page) const {
    return page.empty() ? board().strokes() : board().pages().strokes(page);
}

Point BoardCanvas::originOf(const std::string &page) const {
    const std::optional<PlacedPage> placed = page.empty() ? std::nullopt : pageMap_.page(page);
    return placed ? Point{placed->bounds.left, placed->bounds.top} : Point{0.0F, 0.0F};
}

QRectF BoardCanvas::selectionFrame() const {
    const std::optional<Bounds> bounds = selection_.bounds();
    if (!bounds)
        return {};
    const Bounds live = selection_.live.apply(*bounds);
    const Point origin = originOf(selection_.page);
    const Point a = viewport_.toScreen({live.left + origin.x, live.top + origin.y});
    const Point b = viewport_.toScreen({live.right + origin.x, live.bottom + origin.y});
    return framed({QPointF(a.x, a.y), QPointF(b.x, b.y)});
}

QRectF BoardCanvas::selectionBand() const {
    if (!band_)
        return {};
    const Point a = viewport_.toScreen({band_->left, band_->top});
    const Point b = viewport_.toScreen({band_->right, band_->bottom});
    return {QPointF(a.x, a.y), QPointF(b.x, b.y)};
}

std::vector<Stroke> BoardCanvas::selectionPreview() const {
    const Point origin = originOf(selection_.page);
    Affine placed = selection_.live;
    placed.dx += origin.x;
    placed.dy += origin.y;
    std::vector<Stroke> strokes;
    strokes.reserve(selection_.strokes.size());
    for (const Stroke &stroke : selection_.strokes)
        strokes.push_back(transformed(stroke, placed));
    return strokes;
}

void BoardCanvas::choose(const std::string &page, std::vector<std::size_t> indices,
                         const std::vector<std::string> &pictures) {
    std::ranges::sort(indices);
    const auto repeated = std::ranges::unique(indices);
    indices.erase(repeated.begin(), repeated.end());
    CanvasSelection chosen;
    chosen.page = page;
    const std::vector<Stroke> &strokes = strokesOn(page);
    for (const std::size_t index : indices) {
        if (index < strokes.size() && !strokes[index].points().empty()) {
            chosen.indices.push_back(index);
            chosen.strokes.push_back(strokes[index]);
        }
    }
    for (const std::string &id : pictures)
        if (const Picture *picture = board().picture(id))
            chosen.pictures.push_back(*picture);
    selection_ = std::move(chosen);
    selectionUpdated(true);
}

void BoardCanvas::selectionUpdated(bool membersChanged) {
    if (membersChanged)
        ++selectionVersion_;
    emit selectionChanged();
    update();
    updateDrafts();
}

void BoardCanvas::clearSelection() {
    if (selection_.empty() && !band_)
        return;
    selection_ = {};
    band_.reset();
    selectionUpdated(true);
}

// Whether the chosen strokes are still where they were; pictures follow their ids.
bool BoardCanvas::selectionStands() const {
    const std::vector<Stroke> &strokes = strokesOn(selection_.page);
    for (std::size_t i = 0; i < selection_.indices.size(); ++i) {
        const std::size_t index = selection_.indices[i];
        if (index >= strokes.size() || !sameStroke(strokes[index], selection_.strokes[i]))
            return false;
    }
    return selection_.page.empty() || pageMap_.page(selection_.page).has_value();
}

// After the board changed: a selection whose strokes moved in the list, through an undo or
// a peer, is let go; otherwise its pictures are read again.
void BoardCanvas::refreshSelection() {
    if (selection_.empty())
        return;
    if (!selectionStands()) {
        clearSelection();
        return;
    }
    std::vector<std::string> pictures;
    for (const Picture &picture : selection_.pictures)
        pictures.push_back(picture.id);
    const Affine live = selection_.live;
    choose(selection_.page, selection_.indices, pictures);
    selection_.live = live;
}

// Chooses the topmost stroke, or else picture, at a board position; with `add`, beside what
// is already chosen on that page. Returns false when nothing is there.
bool BoardCanvas::pickAt(Point world, bool add) {
    const std::optional<PlacedPage> placed = pageBoard_ ? pageMap_.pageAt(world) : std::nullopt;
    if (pageBoard_ && !placed)
        return false;
    const std::string page = placed ? placed->id : std::string();
    const Point origin = originOf(page);
    const Point local{world.x - origin.x, world.y - origin.y};
    std::vector<std::size_t> indices;
    std::vector<std::string> pictures;
    const std::vector<Stroke> &strokes = strokesOn(page);
    for (std::size_t i = strokes.size(); i-- > 0 && indices.empty();)
        if (strokeNear(strokes[i], local, hitRadiusPx / viewport_.scale()))
            indices.push_back(i);
    const std::vector<Picture> &all = board().pictures();
    for (std::size_t i = all.size(); indices.empty() && pictures.empty() && i-- > 0;)
        if (all[i].page == page && all[i].bounds().contains(local))
            pictures.push_back(all[i].id);
    if (indices.empty() && pictures.empty())
        return false;
    if (add && page == selection_.page) { // Shift adds to what is chosen
        indices.insert(indices.end(), selection_.indices.begin(), selection_.indices.end());
        for (const Picture &picture : selection_.pictures)
            pictures.push_back(picture.id);
    }
    choose(page, std::move(indices), pictures);
    return true;
}

// Chooses what lies wholly inside a rectangle of the board, or with selectTouching what it
// touches; on a page board, on the page where the drag began or else the first page the
// rectangle touches.
void BoardCanvas::chooseWithin(const Bounds &band, bool add) {
    std::optional<PlacedPage> placed;
    if (pageBoard_) {
        placed = pageMap_.pageAt(gestureStart_);
        const std::vector<PlacedPage> touched = pageMap_.pagesIn(band);
        if (!placed && !touched.empty())
            placed = touched.front();
        if (!placed)
            return;
    }
    const std::string page = placed ? placed->id : std::string();
    const Point origin = originOf(page);
    const Bounds local{band.left - origin.x, band.top - origin.y, band.right - origin.x,
                       band.bottom - origin.y};
    std::vector<std::size_t> indices;
    std::vector<std::string> pictures;
    const std::vector<Stroke> &strokes = strokesOn(page);
    for (std::size_t i = 0; i < strokes.size(); ++i) {
        const std::optional<Bounds> bounds = strokes[i].bounds();
        if (bounds && (selectTouching_ ? touches(strokes[i], local) : within(*bounds, local)))
            indices.push_back(i);
    }
    for (const Picture &picture : board().pictures())
        if (picture.page == page &&
            (selectTouching_ ? overlap(picture.bounds(), local) : within(picture.bounds(), local)))
            pictures.push_back(picture.id);
    if (add && page == selection_.page) {
        indices.insert(indices.end(), selection_.indices.begin(), selection_.indices.end());
        for (const Picture &picture : selection_.pictures)
            if (std::ranges::find(pictures, picture.id) == pictures.end())
                pictures.push_back(picture.id);
        std::ranges::sort(indices);
        indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
    }
    choose(page, std::move(indices), pictures);
}

void BoardCanvas::selectPressed(QPointF position, bool add) {
    gestureStart_ = viewport_.toWorld(toPoint(position));
    // With Shift or Ctrl a drag always chooses more, also when it begins on something.
    handle_ = add ? SelectionHandle::None : handleAt(selectionFrame(), position, handleReachPx);
    if (handle_ == SelectionHandle::None && !add && pickAt(gestureStart_, false))
        handle_ = SelectionHandle::Move;
    if (handle_ != SelectionHandle::None) {
        gesture_ = Gesture::Transforming;
        return;
    }
    if (!add)
        clearSelection();
    band_ = Bounds{gestureStart_.x, gestureStart_.y, gestureStart_.x, gestureStart_.y};
    gesture_ = Gesture::Selecting;
    selectionUpdated(false);
}

void BoardCanvas::selectMoved(QPointF position) {
    const Point world = viewport_.toWorld(toPoint(position));
    if (gesture_ == Gesture::Selecting) {
        band_ = Bounds{std::min(gestureStart_.x, world.x), std::min(gestureStart_.y, world.y),
                       std::max(gestureStart_.x, world.x), std::max(gestureStart_.y, world.y)};
        selectionUpdated(false);
        return;
    }
    const std::optional<Bounds> start = selection_.bounds();
    if (!start || start->right <= start->left || start->bottom <= start->top)
        return;
    if (handle_ == SelectionHandle::Move) {
        selection_.live = {1.0F, 1.0F, world.x - gestureStart_.x, world.y - gestureStart_.y};
    } else {
        // The handle follows the pointer from where it was, though the frame is drawn
        // a little outside the area it stands for.
        const Point grip = handlePoint(*start, handle_);
        const Point pulled{grip.x + world.x - gestureStart_.x, grip.y + world.y - gestureStart_.y};
        selection_.live = affineBetween(
            *start, dragged(*start, handle_, pulled, minSelectionPx / viewport_.scale()));
    }
    selectionUpdated(false);
}

void BoardCanvas::selectReleased(bool add) {
    if (gesture_ == Gesture::Selecting) {
        const Bounds band = *std::exchange(band_, std::nullopt);
        const float slack = clickSlackPx / viewport_.scale();
        const bool click = band.width() <= slack && band.height() <= slack;
        if (!(add && click && pickAt(gestureStart_, true)))
            chooseWithin(band, add);
        selectionUpdated(false);
        return;
    }
    commitSelection();
}

// Writes what the drag did to the board, as part of the current undo step.
void BoardCanvas::commitSelection() {
    const Affine live = std::exchange(selection_.live, Affine{});
    if (!selectionStands()) { // the board changed under it, and its places mean other strokes
        clearSelection();
        return;
    }
    if (live == Affine{} || selection_.empty())
        return;
    const std::optional<std::string> page = landingPage(live);
    if (!page || *page != selection_.page) {
        if (page)
            moveSelectionTo(*page, live);
        selectionUpdated(false); // dropped beside the pages, it is back where it was
        return;
    }
    StrokeChanges changes;
    for (std::size_t i = 0; i < selection_.indices.size(); ++i)
        changes.emplace_back(selection_.indices[i], transformed(selection_.strokes[i], live));
    for (const Picture &picture : selection_.pictures)
        editableBoard().setPictureFrame(picture.id, pictureFrame(picture, live));
    writeSelection(changes);
}

// Puts new strokes in the places of chosen ones, and reads back what the board now holds.
void BoardCanvas::writeSelection(const StrokeChanges &changes) {
    if (selection_.page.empty())
        editableBoard().replaceStrokes(changes);
    else
        editableBoard().pages().replaceStrokes(selection_.page, changes);
    const std::vector<Stroke> &strokes = strokesOn(selection_.page);
    for (std::size_t i = 0; i < selection_.indices.size(); ++i)
        selection_.strokes[i] = strokes.at(selection_.indices[i]); // as the board keeps them
    for (Picture &picture : selection_.pictures)
        if (const Picture *kept = board().picture(picture.id))
            picture = *kept;
    redrawStrokes();
    selectionUpdated(false);
}

void BoardCanvas::recolorSelection() {
    if (readOnly_ || gesture_ != Gesture::None)
        return;
    StrokeChanges changes;
    for (std::size_t i = 0; i < selection_.indices.size(); ++i)
        if (selection_.strokes[i].argb() != penColor_.rgba())
            changes.emplace_back(selection_.indices[i],
                                 recolored(selection_.strokes[i], penColor_.rgba()));
    if (changes.empty())
        return;
    writeSelection(changes);
    editableBoard().endGesture();
}

void BoardCanvas::nudgeSelection(qreal dx, qreal dy) {
    if (readOnly_ || selection_.empty() || gesture_ != Gesture::None)
        return;
    selection_.live = {1.0F, 1.0F, static_cast<float>(dx) / viewport_.scale(),
                       static_cast<float>(dy) / viewport_.scale()};
    commitSelection();
    editableBoard().endGesture();
}

void BoardCanvas::deleteSelection() {
    if (readOnly_ || selection_.empty())
        return;
    pointerCancelled();
    if (!selectionStands()) {
        clearSelection();
        return;
    }
    if (selection_.page.empty())
        editableBoard().removeStrokes(selection_.indices);
    else
        editableBoard().pages().removeStrokes(selection_.page, selection_.indices);
    for (const Picture &picture : selection_.pictures)
        editableBoard().removePicture(picture.id);
    editableBoard().endGesture();
    clearSelection();
    redrawStrokes();
}

void BoardCanvas::selectAll() {
    if (readOnly_)
        return;
    const std::string page = pageBoard_ ? currentPageId_.toStdString() : std::string();
    if (pageBoard_ && page.empty())
        return;
    setTool(Tool::Select);
    std::vector<std::size_t> indices(strokesOn(page).size());
    for (std::size_t i = 0; i < indices.size(); ++i)
        indices[i] = i;
    std::vector<std::string> pictures;
    for (const Picture &picture : board().pictures())
        if (picture.page == page)
            pictures.push_back(picture.id);
    choose(page, std::move(indices), pictures);
}

void BoardCanvas::updateSelectionCursor(QPointF position) {
    if (tool_ != Tool::Select)
        return;
    setCursor(QCursor(cursorFor(handleAt(selectionFrame(), position, handleReachPx))));
}

} // namespace peerchalk
