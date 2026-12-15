#pragma once

#include "board/picture.hpp"
#include "board/stroke.hpp"

#include <QByteArray>

class QMimeData;

#include <optional>
#include <vector>

namespace peerchalk {

// Strokes and pictures copied from a board, in the coordinates they had there. The
// pictures' ids and pages are not kept: a paste gives them new ones.
struct CopiedSelection {
    std::vector<Stroke> strokes;
    std::vector<Picture> pictures;
};

inline constexpr char selectionMimeType[] = "application/x-peerchalk-selection";

[[nodiscard]] QByteArray encodeSelection(const CopiedSelection &selection);
// Reads what encodeSelection wrote. The clipboard is anyone's to fill, so anything
// malformed, or a picture a board would refuse, gives nullopt.
[[nodiscard]] std::optional<CopiedSelection> decodeSelection(const QByteArray &data);

// Puts a selection on the system clipboard, in PeerChalk's own format and as a line of
// text that names the copy: where only the text survives (the browser), this app still
// finds what it copied by that name.
void copyToClipboard(const CopiedSelection &selection);
// The selection on the clipboard; nullopt when something else was copied since.
[[nodiscard]] std::optional<CopiedSelection> copiedSelection();
// As copiedSelection, for the given clipboard contents. Where writing to the clipboard can
// be refused (a browser without the permission), `writesMayFail` makes what this app
// copied last stand unless the clipboard holds a picture, which is then newer or wanted.
[[nodiscard]] std::optional<CopiedSelection> copiedSelectionIn(const QMimeData *data,
                                                               bool writesMayFail);

} // namespace peerchalk
