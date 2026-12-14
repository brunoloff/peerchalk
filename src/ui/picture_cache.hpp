#pragma once

#include <QHash>
#include <QImage>
#include <QSet>
#include <QString>

namespace peerchalk {

class BlobStore;

// The decoded images of the pictures on boards, read from the blob store the first time
// each is asked for. Not safe for several threads at once: canvases use it while they are
// drawn, when the interface thread waits, and exports use it from the interface thread.
class PictureCache {
  public:
    // Past this many images, all are let go and those still shown are decoded again.
    static constexpr qsizetype maxImages = 48;

    explicit PictureCache(const BlobStore &blobs) : blobs_(blobs) {}

    // The image of a blob; null while the blob is not on this device, or is not an image.
    [[nodiscard]] QImage image(const QString &hash);
    // Blobs may have arrived: those that were missing are looked for again.
    void forgetMissing() { missing_.clear(); }

  private:
    const BlobStore &blobs_;
    QHash<QString, QImage> images_;
    QSet<QString> missing_;
};

} // namespace peerchalk
