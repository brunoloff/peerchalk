#include "ui/picture_cache.hpp"

#include "library/blob_store.hpp"

namespace peerchalk {

QImage PictureCache::image(const QString &hash) {
    if (const auto found = images_.constFind(hash); found != images_.constEnd())
        return *found;
    if (missing_.contains(hash))
        return {};
    const std::shared_ptr<const Bytes> data = blobs_.get(hash);
    const QImage image =
        data ? QImage::fromData(reinterpret_cast<const uchar *>(data->data()), int(data->size()))
             : QImage();
    if (image.isNull()) {
        missing_.insert(hash);
        return {};
    }
    if (images_.size() >= maxImages)
        images_.erase(images_.begin()); // one makes room; clearing would reread all in view
    images_.insert(hash, image);
    return image;
}

} // namespace peerchalk
