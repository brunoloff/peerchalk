// Board's pictures. The document's "pictures" map holds one map per picture, by id, with the
// string "blob", the numbers x, y, width, height and order and, on page boards, the id of
// its "page". Versions that do not know pictures keep the map as it is.
#include "board/board_native.hpp"
#include "board/board_pages.hpp"

#include <algorithm>

namespace peerchalk {
namespace {

bool validFrame(const Picture &picture) {
    return std::isfinite(picture.x) && std::isfinite(picture.y) &&
           picture.width >= Picture::minSize && picture.width <= Picture::maxSize &&
           picture.height >= Picture::minSize && picture.height <= Picture::maxSize;
}

// A picture from a peer that does not make sense is left out.
std::optional<Picture> readPicture(const char *id, const Branch *map, const YTransaction *txn) {
    const auto x = mapNumber(map, txn, "x");
    const auto y = mapNumber(map, txn, "y");
    const auto width = mapNumber(map, txn, "width");
    const auto height = mapNumber(map, txn, "height");
    Picture picture;
    picture.id = id;
    picture.blob = mapString(map, txn, "blob");
    if (!x || !y || !width || !height || picture.blob.empty())
        return std::nullopt;
    picture.page = mapString(map, txn, "page");
    picture.x = float(*x);
    picture.y = float(*y);
    picture.width = float(*width);
    picture.height = float(*height);
    picture.order = mapNumber(map, txn, "order").value_or(0.0);
    return validFrame(picture) ? std::optional(picture) : std::nullopt;
}

void writeFrame(const Branch *map, YTransaction *txn, const Picture &picture) {
    const YInput x = yinput_float(picture.x);
    const YInput y = yinput_float(picture.y);
    const YInput width = yinput_float(picture.width);
    const YInput height = yinput_float(picture.height);
    ymap_insert(map, txn, "x", &x);
    ymap_insert(map, txn, "y", &y);
    ymap_insert(map, txn, "width", &width);
    ymap_insert(map, txn, "height", &height);
}

void writePage(const Branch *map, YTransaction *txn, const std::string &page) {
    if (page.empty()) {
        ymap_remove(map, txn, "page");
        return;
    }
    const YInput input = yinput_string(page.c_str());
    ymap_insert(map, txn, "page", &input);
}

void insertPicture(const Branch *pictures, YTransaction *txn, const Picture &picture,
                   double order) {
    const YInput input = yinput_ymap(nullptr, nullptr, 0);
    ymap_insert(pictures, txn, picture.id.c_str(), &input);
    const Output created(ymap_get(pictures, txn, picture.id.c_str()), youtput_destroy);
    const Branch *map = youtput_read_ymap(created.get());
    writeFrame(map, txn, picture);
    const YInput blob = yinput_string(picture.blob.c_str());
    const YInput rank = yinput_float(order);
    ymap_insert(map, txn, "blob", &blob);
    ymap_insert(map, txn, "order", &rank);
    writePage(map, txn, picture.page);
}

} // namespace

void Board::picturesChanged() {
    picturesStale_ = true;
    if (listener_)
        listener_();
}

const std::vector<Picture> &Board::pictures() const {
    if (!picturesStale_)
        return pictures_;
    pictures_.clear();
    const BoardTransaction txn = native_->read();
    std::unique_ptr<YMapIter, decltype(&ymap_iter_destroy)> entries(
        ymap_iter(native_->pictures, txn.get()), ymap_iter_destroy);
    while (YMapEntry *raw = ymap_iter_next(entries.get())) {
        const std::unique_ptr<YMapEntry, decltype(&ymap_entry_destroy)> entry(raw,
                                                                              ymap_entry_destroy);
        if (entry->value->tag != Y_MAP)
            continue;
        if (auto picture = readPicture(entry->key, youtput_read_ymap(entry->value), txn.get()))
            pictures_.push_back(*std::move(picture));
    }
    std::ranges::sort(pictures_, [](const Picture &a, const Picture &b) {
        return a.order != b.order ? a.order < b.order : a.id < b.id;
    });
    picturesStale_ = false;
    return pictures_;
}

const Picture *Board::picture(const std::string &id) const {
    const std::vector<Picture> &all = pictures();
    const auto found = std::ranges::find(all, id, &Picture::id);
    return found != all.end() ? &*found : nullptr;
}

std::set<std::string> Board::pictureBlobs() const {
    std::set<std::string> blobs;
    for (const Picture &picture : pictures())
        blobs.insert(picture.blob);
    return blobs;
}

std::set<std::string> Board::blobs() const {
    std::set<std::string> all = pages_->pdfBlobs();
    all.merge(pictureBlobs());
    return all;
}

void Board::addPicture(const Picture &picture) {
    addPictures({picture});
    endGesture();
}

void Board::addPictures(const std::vector<Picture> &added) {
    for (const Picture &picture : added) {
        if (picture.id.empty() || picture.blob.empty() || !validFrame(picture))
            throw std::invalid_argument("Picture id, image or frame is invalid");
        if (this->picture(picture.id) != nullptr)
            throw std::invalid_argument("A picture with this id already exists");
        const double order = pictures().empty() ? 1.0 : pictures().back().order + 1.0;
        const BoardTransaction txn = native_->write(true);
        insertPicture(native_->pictures, txn.get(), picture, order);
    }
}

void Board::setPictureFrame(const std::string &id, const Bounds &frame) {
    const Picture *old = picture(id);
    if (old == nullptr)
        return;
    Picture changed = *old;
    changed.x = frame.left;
    changed.y = frame.top;
    changed.width = frame.width();
    changed.height = frame.height();
    if (!validFrame(changed))
        throw std::invalid_argument("Picture frame is invalid");
    const BoardTransaction txn = native_->write(true);
    const Output map(ymap_get(native_->pictures, txn.get(), id.c_str()), youtput_destroy);
    writeFrame(youtput_read_ymap(map.get()), txn.get(), changed);
}

void Board::movePicture(const std::string &id, const std::string &page, const Bounds &frame) {
    setPictureFrame(id, frame);
    if (picture(id) == nullptr)
        return;
    const BoardTransaction txn = native_->write(true);
    const Output map(ymap_get(native_->pictures, txn.get(), id.c_str()), youtput_destroy);
    writePage(youtput_read_ymap(map.get()), txn.get(), page);
}

void Board::removePicture(const std::string &id) {
    if (picture(id) == nullptr)
        return;
    const BoardTransaction txn = native_->write(true);
    ymap_remove(native_->pictures, txn.get(), id.c_str());
}

} // namespace peerchalk
