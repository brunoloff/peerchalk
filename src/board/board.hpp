#pragma once

#include "board/picture.hpp"
#include "board/stroke.hpp"
#include "board/stroke_codec.hpp"
#include "board/text_box.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace peerchalk {

class BoardPages;

// True when any part of the stroke, including its width, lies within radius of point.
[[nodiscard]] bool strokeNear(const Stroke &stroke, Point point, float radius);

// The strokes on one board, kept in a Yrs document so that peers can merge their
// changes. Strokes live in the document's "strokes" array, one encodeStroke() binary
// per entry, in drawing order; strokes() mirrors that array. Text boxes live beside them
// (see board_text.cpp). Undo reverts only this replica's own changes, never ones applied
// from peers.
class Board {
  public:
    Board();
    ~Board();
    Board(const Board &) = delete;
    Board &operator=(const Board &) = delete;
    Board(Board &&) = delete;
    Board &operator=(Board &&) = delete;

    // Entries a peer sent that could not be decoded appear as strokes with no points.
    [[nodiscard]] const std::vector<Stroke> &strokes() const { return strokes_; }
    // Union of all stroke, text box and picture bounds, leaving out those on pages; empty when the
    // board shows nothing.
    [[nodiscard]] std::optional<Bounds> contentBounds() const;
    [[nodiscard]] bool canUndo() const;

    void addStroke(const Stroke &stroke);
    // Removes every stroke and text box near point (not those on pages) and returns how
    // many. Removals
    // until endGesture() form one undo step. Throws std::invalid_argument for
    // non-finite input or a negative radius.
    std::size_t eraseNear(Point point, float radius);
    // For the selection tool: puts new strokes in the place of those at the given indices,
    // or removes them. Indices past the end are ignored. The changes join the current undo
    // step until endGesture().
    void replaceStrokes(const StrokeChanges &changes);
    void removeStrokes(const std::vector<std::size_t> &indices);
    // Adds strokes at the end, as a paste does; they too join the current undo step.
    void addStrokes(const std::vector<Stroke> &strokes);
    void endGesture();
    // Reverts this replica's latest step; returns false when there is nothing to undo.
    bool undo();

    // Text boxes by id. These read the document, so they must not be called from the change
    // listener; the pointers and references last until the next change.
    [[nodiscard]] const std::vector<TextBox> &textBoxes() const;
    [[nodiscard]] const TextBox *textBox(const std::string &id) const;
    // Throws std::invalid_argument for an invalid box or an id already in use.
    void addTextBox(const TextBox &box);
    // These change the box with box.id / id, if it still exists. Their changes join the
    // current undo step until endGesture(). Invalid input throws std::invalid_argument.
    void setTextBoxFrame(const TextBox &box); // everything except the body
    void setTextBoxBody(const std::string &id, const RichText &body);
    void removeTextBox(const std::string &id);
    // How tall the interface laid the box out; kept on this device only.
    void setTextBoxHeight(const std::string &id, float height);
    [[nodiscard]] Bounds textBoxBounds(const TextBox &box) const;

    // Pictures by id, in the order they lie (the last on top). Like the text boxes, these
    // read the document and must not be called from the change listener.
    [[nodiscard]] const std::vector<Picture> &pictures() const;
    [[nodiscard]] const Picture *picture(const std::string &id) const;
    // The image blobs the pictures show, and with them the PDFs of a page board: the files
    // that travel beside the document.
    [[nodiscard]] std::set<std::string> pictureBlobs() const;
    [[nodiscard]] std::set<std::string> blobs() const;
    // One undo step. Throws std::invalid_argument for an invalid picture or an id in use.
    void addPicture(const Picture &picture);
    // These change the picture with the id, if it still exists, and join the current undo
    // step until endGesture(). An invalid frame throws std::invalid_argument.
    void setPictureFrame(const std::string &id, const Bounds &frame);
    // Puts the picture on another page (none, on an infinite board) with a frame there.
    void movePicture(const std::string &id, const std::string &page, const Bounds &frame);
    // As addPicture for several, without ending the undo step.
    void addPictures(const std::vector<Picture> &pictures);
    void removePicture(const std::string &id);

    // Synchronisation with peers, using Yrs v1 encodings.
    [[nodiscard]] Bytes stateVector() const;
    // The changes a peer with the given state vector is missing.
    // Throws std::invalid_argument for an empty or malformed state vector.
    [[nodiscard]] Bytes difference(ByteView stateVector) const;
    // Applies a peer's update; returns false when it is empty or malformed.
    bool apply(ByteView update);
    // The whole document as one update, for saving; apply() loads it into a new board.
    [[nodiscard]] Bytes encodeState() const;
    // The Yrs client id this replica writes with.
    [[nodiscard]] std::uint64_t clientId() const;

    // The board's name, kept in the document ("meta" map) for boards stored in a repository;
    // empty when none was set. setName must not be called from the change listener.
    [[nodiscard]] std::string name() const;
    void setName(const std::string &name);

    // Called after every change to the board, local or from a peer, while the change is
    // still being committed: the listener must not start another change or read the
    // document through Yrs (stateVector, encodeState, textBoxes...); strokes() is up to date.
    void setChangeListener(std::function<void()> listener) { listener_ = std::move(listener); }

    // The page-board side of the document (board_pages.hpp); undo and endGesture cover it.
    [[nodiscard]] BoardPages &pages() { return *pages_; }
    [[nodiscard]] const BoardPages &pages() const { return *pages_; }

    // The Yrs side, defined in board_native.hpp for the board's own source files.
    struct Native;

  private:
    void applyArrayDelta(const void *event);
    void textChanged();
    void picturesChanged();
    std::size_t eraseTextBoxesNear(Point point, float radius);

    std::unique_ptr<Native> native_;
    std::vector<Stroke> strokes_;
    mutable std::vector<TextBox> textBoxes_;
    mutable bool textBoxesStale_{true};
    std::map<std::string, float> textBoxHeights_;
    mutable std::vector<Picture> pictures_;
    mutable bool picturesStale_{true};
    std::function<void()> listener_;
    std::unique_ptr<BoardPages> pages_; // after native_, so it goes first
};

} // namespace peerchalk
