// Library: pictures put on boards, kept in the blob store like PDFs.
#include "ui/library.hpp"

#include "library/files.hpp"
#include "ui/web_files.hpp"

#include <QBuffer>
#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>

#include <stdexcept>

namespace peerchalk {
namespace {

constexpr qsizetype maxPictureFileBytes = qsizetype(64) << 20;
constexpr qsizetype maxStoredBytes = qsizetype(4) << 20; // larger files are stored again, smaller
constexpr int maxPictureSide = 3200;                     // pixels; larger pictures are scaled down

QByteArray encoded(const QImage &image) {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    const bool saved =
        image.hasAlphaChannel() ? image.save(&buffer, "PNG") : image.save(&buffer, "JPEG", 88);
    if (!saved)
        throw std::runtime_error("The picture could not be stored");
    return bytes;
}

} // namespace

QVariantMap Library::storePicture(const QByteArray &file) {
    QVariantMap stored;
    attempt([&] {
        QImage image = QImage::fromData(file);
        if (image.isNull())
            throw std::runtime_error("This is not a picture that PeerChalk can show");
        QByteArray contents = file;
        if (std::max(image.width(), image.height()) > maxPictureSide) {
            image = image.scaled(maxPictureSide, maxPictureSide, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
            contents = encoded(image);
        } else if (file.size() > maxStoredBytes) {
            contents = encoded(image);
        }
        stored = {{QStringLiteral("blob"), blobs_.put(contents)},
                  {QStringLiteral("width"), image.width()},
                  {QStringLiteral("height"), image.height()}};
    });
    return stored;
}

QVariantMap Library::addPictureFile(const QUrl &file) {
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    std::optional<QByteArray> contents;
    const bool read = attempt([&] {
        if (QFileInfo(path).size() > maxPictureFileBytes)
            throw std::runtime_error("Pictures of up to 64 MB can be added");
        contents = readFile(path);
        if (!contents)
            throw std::runtime_error("The file is no longer there");
    });
    return read ? storePicture(*contents) : QVariantMap();
}

QVariantMap Library::pastePicture() {
    const QMimeData *data = QGuiApplication::clipboard()->mimeData();
    if (data == nullptr)
        return {};
    if (data->hasImage()) {
        const QImage image = qvariant_cast<QImage>(data->imageData());
        QByteArray bytes;
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::WriteOnly);
        if (!image.isNull() && image.save(&buffer, "PNG"))
            return storePicture(bytes);
    }
    for (const QUrl &url : data->urls()) // a picture file copied in a file manager
        if (url.isLocalFile())
            return addPictureFile(url);
    return {}; // nothing to paste here; not an error
}

void Library::pickPicture() {
#ifdef __EMSCRIPTEN__
    pickFile(QStringLiteral("image/png,image/jpeg,image/gif,image/webp,image/bmp"),
             [this](QByteArray contents, QString) {
                 const QVariantMap stored = storePicture(contents);
                 if (!stored.isEmpty())
                     emit picturePicked(stored);
             });
#else
    emit errorOccurred(tr("This file picker is only available in a browser"));
#endif
}

} // namespace peerchalk
