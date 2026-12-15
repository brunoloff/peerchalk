#include "board/board.hpp"
#include "board/board_pages.hpp"
#include "board/stroke_transform.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace peerchalk {
namespace {

Stroke strokeAt(float x, float y, float width = 2.0F) {
    Stroke stroke(0xFF000000U, width);
    stroke.addPoint({x, y, 1.0F});
    stroke.addPoint({x + 10.0F, y + 20.0F, 0.5F});
    return stroke;
}

Picture pictureAt(const std::string &id, float x, float y) {
    Picture picture;
    picture.id = id;
    picture.blob = "abc";
    picture.x = x;
    picture.y = y;
    picture.width = 100.0F;
    picture.height = 50.0F;
    return picture;
}

TEST(StrokeTransform, MapsOneAreaOntoAnother) {
    const Affine affine = affineBetween({10.0F, 10.0F, 20.0F, 30.0F}, {0.0F, 0.0F, 30.0F, 20.0F});
    EXPECT_FLOAT_EQ(affine.sx, 3.0F);
    EXPECT_FLOAT_EQ(affine.sy, 1.0F);
    const Stroke moved = transformed(strokeAt(10.0F, 10.0F), affine);
    EXPECT_FLOAT_EQ(moved.points()[0].x, 0.0F);
    EXPECT_FLOAT_EQ(moved.points()[1].x, 30.0F);
    EXPECT_FLOAT_EQ(moved.points()[1].y, 20.0F);
    EXPECT_FLOAT_EQ(moved.points()[1].pressure, 0.5F);
    EXPECT_FLOAT_EQ(moved.width(), 2.0F); // stretched one way: the line stays as thick
    EXPECT_FLOAT_EQ(transformed(strokeAt(0.0F, 0.0F), {2.0F, 2.0F, 0.0F, 0.0F}).width(), 4.0F);
    EXPECT_THROW((void)affineBetween({0.0F, 0.0F, 0.0F, 5.0F}, {0.0F, 0.0F, 1.0F, 1.0F}),
                 std::invalid_argument);
}

TEST(BoardSelection, ReplacesAndRemovesStrokesInPlaceAsOneUndoStep) {
    Board board;
    for (float x : {0.0F, 100.0F, 200.0F})
        board.addStroke(strokeAt(x, 0.0F));
    board.replaceStrokes(
        {{0, strokeAt(5.0F, 5.0F)}, {2, strokeAt(205.0F, 5.0F)}, {9, strokeAt(0.0F, 0.0F)}});
    board.endGesture();
    ASSERT_EQ(board.strokes().size(), 3U);
    EXPECT_FLOAT_EQ(board.strokes()[0].points()[0].x, 5.0F);
    EXPECT_FLOAT_EQ(board.strokes()[1].points()[0].x, 100.0F);
    EXPECT_FLOAT_EQ(board.strokes()[2].points()[0].x, 205.0F);
    ASSERT_TRUE(board.undo());
    EXPECT_FLOAT_EQ(board.strokes()[0].points()[0].x, 0.0F);
    EXPECT_FLOAT_EQ(board.strokes()[2].points()[0].x, 200.0F);
    board.removeStrokes({2, 0, 0, 7});
    board.endGesture();
    ASSERT_EQ(board.strokes().size(), 1U);
    EXPECT_FLOAT_EQ(board.strokes()[0].points()[0].x, 100.0F);
    ASSERT_TRUE(board.undo());
    EXPECT_EQ(board.strokes().size(), 3U);
}

TEST(BoardSelection, ChangesTheStrokesOfAPage) {
    Board board;
    board.pages().start(paperA4, "Notes");
    const std::string page = board.pages().columns().at(0).items.at(0).id;
    board.pages().addStroke(page, strokeAt(1.0F, 1.0F));
    board.pages().addStroke(page, strokeAt(50.0F, 1.0F));
    board.pages().replaceStrokes(page, {{1, strokeAt(60.0F, 1.0F)}});
    board.pages().replaceStrokes("no such page", {{0, strokeAt(0.0F, 0.0F)}});
    EXPECT_FLOAT_EQ(board.pages().strokes(page).at(1).points()[0].x, 60.0F);
    board.pages().removeStrokes(page, {0});
    ASSERT_EQ(board.pages().strokes(page).size(), 1U);
    EXPECT_FLOAT_EQ(board.pages().strokes(page)[0].points()[0].x, 60.0F);
}

TEST(BoardSelection, AddsSeveralStrokesAsOneUndoStep) {
    Board board;
    board.addStroke(strokeAt(0.0F, 0.0F));
    board.addStrokes({strokeAt(10.0F, 0.0F), strokeAt(20.0F, 0.0F)});
    board.addPictures({pictureAt("a", 0.0F, 0.0F), pictureAt("b", 5.0F, 5.0F)});
    board.endGesture();
    ASSERT_EQ(board.strokes().size(), 3U);
    EXPECT_FLOAT_EQ(board.strokes()[2].points()[0].x, 20.0F);
    EXPECT_EQ(board.pictures().size(), 2U);
    ASSERT_TRUE(board.undo()); // the strokes and the pictures together
    EXPECT_EQ(board.strokes().size(), 1U);
    EXPECT_TRUE(board.pictures().empty());
    board.pages().addStrokes("no such page", {strokeAt(0.0F, 0.0F)}); // ignored
    EXPECT_THROW(board.addPictures({pictureAt("", 0.0F, 0.0F)}), std::invalid_argument);
}

TEST(BoardPictures, MoveToAnotherPageWithTheirFrame) {
    Board board;
    board.pages().start(paperA4, "Notes");
    const std::string column = board.pages().columns().at(0).id;
    const std::string first = board.pages().columns().at(0).items.at(0).id;
    board.pages().insertItem(column, "", ColumnItemKind::Page);
    const std::string second = board.pages().columns().at(0).items.at(1).id;
    Picture picture = pictureAt("p", 0.0F, 0.0F);
    picture.page = first;
    board.addPicture(picture);
    board.movePicture("p", second, {10.0F, 20.0F, 110.0F, 70.0F});
    board.endGesture();
    EXPECT_EQ(board.picture("p")->page, second);
    EXPECT_EQ(board.picture("p")->bounds(), (Bounds{10.0F, 20.0F, 110.0F, 70.0F}));
    board.movePicture("gone", second, {0.0F, 0.0F, 50.0F, 50.0F}); // ignored
    ASSERT_TRUE(board.undo());
    EXPECT_EQ(board.picture("p")->page, first);
    EXPECT_EQ(board.picture("p")->bounds(), (Bounds{0.0F, 0.0F, 100.0F, 50.0F}));
}

TEST(BoardPictures, AreKeptInOrderAndReachPeers) {
    Board board;
    board.addPicture(pictureAt("b", 0.0F, 0.0F));
    board.addPicture(pictureAt("a", 10.0F, 10.0F));
    ASSERT_EQ(board.pictures().size(), 2U);
    EXPECT_EQ(board.pictures()[0].id, "b"); // the later one lies on top
    EXPECT_EQ(board.pictures()[1].id, "a");
    board.setPictureFrame("b", {5.0F, 6.0F, 45.0F, 26.0F});
    board.endGesture();
    Board peer;
    ASSERT_TRUE(peer.apply(board.difference(peer.stateVector())));
    ASSERT_NE(peer.picture("b"), nullptr);
    EXPECT_EQ(peer.picture("b")->bounds(), (Bounds{5.0F, 6.0F, 45.0F, 26.0F}));
    EXPECT_EQ(peer.pictureBlobs(), std::set<std::string>{"abc"});
    EXPECT_EQ(*board.contentBounds(), (Bounds{5.0F, 6.0F, 110.0F, 60.0F}));
    ASSERT_TRUE(board.undo());
    EXPECT_EQ(board.picture("b")->bounds(), (Bounds{0.0F, 0.0F, 100.0F, 50.0F}));
    board.removePicture("a");
    EXPECT_EQ(board.pictures().size(), 1U);
}

TEST(BoardPictures, RejectInvalidOnesAndGoWithTheirPage) {
    Board board;
    board.pages().start(paperA4, "Notes");
    const std::string column = board.pages().columns().at(0).id;
    const std::string page = board.pages().columns().at(0).items.at(0).id;
    Picture picture = pictureAt("p", 0.0F, 0.0F);
    picture.page = page;
    board.addPicture(picture);
    EXPECT_THROW(board.addPicture(picture), std::invalid_argument); // id in use
    Picture tiny = pictureAt("t", 0.0F, 0.0F);
    tiny.width = 1.0F;
    EXPECT_THROW(board.addPicture(tiny), std::invalid_argument);
    EXPECT_THROW(board.setPictureFrame("p", {0.0F, 0.0F, 1.0F, 1.0F}), std::invalid_argument);
    board.setPictureFrame("gone", {0.0F, 0.0F, 50.0F, 50.0F}); // ignored
    board.pages().removeItem(column, page);
    EXPECT_TRUE(board.pictures().empty());
}

} // namespace
} // namespace peerchalk
