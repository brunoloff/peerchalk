#include "ui/selection_clipboard.hpp"

#include "board/stroke_codec.hpp"

#include <QClipboard>
#include <QDataStream>
#include <QGuiApplication>
#include <QIODevice>
#include <QMimeData>
#include <QUuid>

#include <cmath>
#include <utility>

namespace peerchalk {
namespace {

constexpr quint32 magic = 0x5043534CU; // "PCSL"
constexpr quint32 maxStrokes = 100000;
constexpr quint32 maxPictures = 1000;
constexpr qsizetype maxBlobName = 128;

// What this app copied last, and the text that names it on the clipboard.
struct OwnCopy {
    QString name;
    CopiedSelection selection;
};

OwnCopy &ownCopy() {
    static OwnCopy copy;
    return copy;
}

bool validPicture(const Picture &picture) {
    return !picture.blob.empty() && std::isfinite(picture.x) && std::isfinite(picture.y) &&
           picture.width >= Picture::minSize && picture.width <= Picture::maxSize &&
           picture.height >= Picture::minSize && picture.height <= Picture::maxSize;
}

bool readStrokes(QDataStream &in, std::vector<Stroke> &strokes) {
    quint32 count = 0;
    in >> count;
    if (in.status() != QDataStream::Ok || count > maxStrokes)
        return false;
    for (quint32 i = 0; i < count; ++i) {
        QByteArray encoded;
        in >> encoded;
        const std::optional<Stroke> stroke =
            decodeStroke({reinterpret_cast<const std::byte *>(encoded.constData()),
                          static_cast<std::size_t>(encoded.size())});
        if (in.status() != QDataStream::Ok || !stroke)
            return false;
        strokes.push_back(*stroke);
    }
    return true;
}

bool readPictures(QDataStream &in, std::vector<Picture> &pictures) {
    quint32 count = 0;
    in >> count;
    if (in.status() != QDataStream::Ok || count > maxPictures)
        return false;
    for (quint32 i = 0; i < count; ++i) {
        QByteArray blob;
        Picture picture;
        in >> blob >> picture.x >> picture.y >> picture.width >> picture.height;
        picture.blob = blob.toStdString();
        if (in.status() != QDataStream::Ok || blob.size() > maxBlobName || !validPicture(picture))
            return false;
        pictures.push_back(std::move(picture));
    }
    return true;
}

} // namespace

QByteArray encodeSelection(const CopiedSelection &selection) {
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_6_0);
    out.setFloatingPointPrecision(QDataStream::SinglePrecision);
    out << magic << static_cast<quint32>(selection.strokes.size());
    for (const Stroke &stroke : selection.strokes) {
        const Bytes encoded = encodeStroke(stroke);
        out << QByteArray(reinterpret_cast<const char *>(encoded.data()),
                          static_cast<qsizetype>(encoded.size()));
    }
    out << static_cast<quint32>(selection.pictures.size());
    for (const Picture &picture : selection.pictures)
        out << QByteArray::fromStdString(picture.blob) << picture.x << picture.y << picture.width
            << picture.height;
    return data;
}

std::optional<CopiedSelection> decodeSelection(const QByteArray &data) {
    QDataStream in(data);
    in.setVersion(QDataStream::Qt_6_0);
    in.setFloatingPointPrecision(QDataStream::SinglePrecision);
    quint32 found = 0;
    in >> found;
    CopiedSelection selection;
    if (in.status() != QDataStream::Ok || found != magic || !readStrokes(in, selection.strokes) ||
        !readPictures(in, selection.pictures) || !in.atEnd())
        return std::nullopt;
    return selection;
}

void copyToClipboard(const CopiedSelection &selection) {
    OwnCopy &own = ownCopy();
    own.name =
        QStringLiteral("PeerChalk selection ") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    own.selection = selection;
    auto *data = new QMimeData; // the clipboard takes it
    data->setData(QLatin1StringView(selectionMimeType), encodeSelection(selection));
    data->setText(own.name);
    QGuiApplication::clipboard()->setMimeData(data);
}

std::optional<CopiedSelection> copiedSelection() {
#ifdef Q_OS_WASM
    const bool writesMayFail = true;
#else
    const bool writesMayFail = false;
#endif
    return copiedSelectionIn(QGuiApplication::clipboard()->mimeData(), writesMayFail);
}

std::optional<CopiedSelection> copiedSelectionIn(const QMimeData *data, bool writesMayFail) {
    if (data == nullptr)
        return std::nullopt;
    if (data->hasFormat(QLatin1StringView(selectionMimeType)))
        return decodeSelection(data->data(QLatin1StringView(selectionMimeType)));
    const OwnCopy &own = ownCopy();
    if (own.name.isEmpty())
        return std::nullopt;
    if (data->text() == own.name || (writesMayFail && !data->hasImage()))
        return own.selection;
    return std::nullopt;
}

} // namespace peerchalk
