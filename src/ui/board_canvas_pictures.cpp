// Pictures on BoardCanvas: drawing them under the strokes, and placing new ones.
#include "ui/board_canvas.hpp"

#include "ui/conversions.hpp"
#include "ui/pdf_textures.hpp"
#include "ui/picture_cache.hpp"
#include "ui/scene_nodes.hpp"

#include <QSGNode>
#include <QUuid>

#include <algorithm>

namespace peerchalk {
namespace {

constexpr float placedShare = 0.8F; // of the view or page a new picture may cover
const QColor waitingColor(0x1C, 0x1B, 0x19, 0x1F);

bool overlaps(const Bounds &a, const Bounds &b) {
    return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
}

// A frame of the given size centred on `centre`, shrunk to placedShare of `area` when it is
// larger and moved to lie inside it.
Bounds fitted(float width, float height, Point centre, const Bounds &area) {
    const float scale =
        std::min({1.0F, placedShare * area.width() / width, placedShare * area.height() / height});
    const float w = std::max(Picture::minSize, width * scale);
    const float h = std::max(Picture::minSize, height * scale);
    const float left =
        std::clamp(centre.x - w / 2.0F, area.left, std::max(area.left, area.right - w));
    const float top =
        std::clamp(centre.y - h / 2.0F, area.top, std::max(area.top, area.bottom - h));
    return {left, top, left + w, top + h};
}

} // namespace

// Where a picture is on the board, following the drag of a selection it is part of; nullopt
// when its page is gone or it belongs to the other kind of board.
std::optional<Bounds> BoardCanvas::pictureArea(const Picture &picture) const {
    if (picture.page.empty() == pageBoard_)
        return std::nullopt;
    if (pageBoard_ && !pageMap_.page(picture.page))
        return std::nullopt;
    const Point origin = originOf(picture.page);
    const Bounds own = selection_.holdsPicture(picture.id) ? selection_.live.apply(picture.bounds())
                                                           : picture.bounds();
    return Bounds{own.left + origin.x, own.top + origin.y, own.right + origin.x,
                  own.bottom + origin.y};
}

void BoardCanvas::appendPictures(QSGNode *parent, PdfTextureNode &textures) const {
    PictureCache *cache = document_ != nullptr ? document_->pictures() : nullptr;
    if (window() == nullptr)
        return;
    const Bounds visible =
        viewport_.visibleWorld(static_cast<float>(width()), static_cast<float>(height()));
    std::vector<Bounds> waiting;
    for (const Picture &picture : board().pictures()) {
        const std::optional<Bounds> area = pictureArea(picture);
        if (!area || !overlaps(*area, visible))
            continue;
        const QImage image =
            cache != nullptr ? cache->image(QString::fromStdString(picture.blob)) : QImage();
        if (image.isNull())
            waiting.push_back(*area); // its image has not reached this device yet
        else
            appendImage(parent, textures, image, *area);
    }
    if (!waiting.empty())
        parent->appendChildNode(createRectsNode(waiting, waitingColor));
}

bool BoardCanvas::placePicture(const QString &blob, qreal width, qreal height, QPointF at) {
    if (readOnly_ || blob.isEmpty() || !(width >= 1.0) || !(height >= 1.0))
        return false;
    pointerCancelled();
    Point centre = viewport_.toWorld(toPoint(at));
    Bounds area = viewport_.visibleWorld(static_cast<float>(this->width()),
                                         static_cast<float>(this->height()));
    Picture picture;
    if (pageBoard_) { // on the page under the point, or else the one in the middle of the view
        std::optional<PlacedPage> page = pageMap_.pageAt(centre);
        if (!page)
            page = pageMap_.page(currentPageId_.toStdString());
        if (!page)
            return false;
        if (!page->bounds.contains(centre))
            centre = {(page->bounds.left + page->bounds.right) / 2.0F,
                      std::clamp(centre.y, page->bounds.top, page->bounds.bottom)};
        area = page->bounds;
        picture.page = page->id;
    }
    const Bounds frame = fitted(float(width), float(height), centre, area);
    const Point origin = originOf(picture.page);
    picture.id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
    picture.blob = blob.toStdString();
    picture.x = frame.left - origin.x;
    picture.y = frame.top - origin.y;
    picture.width = frame.width();
    picture.height = frame.height();
    editableBoard().addPicture(picture);
    setTool(Tool::Select); // ready to be moved and resized
    choose(picture.page, {}, {picture.id});
    return true;
}

} // namespace peerchalk
