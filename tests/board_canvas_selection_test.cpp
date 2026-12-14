#include "ui/board_canvas.hpp"

#include <QQuickWindow>
#include <QSignalSpy>
#include <QTest>

#include <gtest/gtest.h>

namespace peerchalk {
namespace {

using Handle = SelectionHandle;

TEST(CanvasSelectionFrame, FindsHandlesAndLeavesOutSidesOfSmallFrames) {
    const QRectF frame(100, 100, 200, 30);
    EXPECT_EQ(handleAt(frame, {102, 98}, 10), Handle::TopLeft);
    EXPECT_EQ(handleAt(frame, {200, 103}, 10), Handle::Top);
    EXPECT_EQ(handleAt(frame, {285, 115}, 10), Handle::Move); // too short for a side handle
    EXPECT_EQ(handleAt(frame, {150, 115}, 10), Handle::Move);
    EXPECT_EQ(handleAt(frame, {50, 50}, 10), Handle::None);
    EXPECT_EQ(handleAt({}, {0, 0}, 10), Handle::None);
}

TEST(CanvasSelectionFrame, CornersKeepProportionsAndSidesStretch) {
    const Bounds start{0.0F, 0.0F, 100.0F, 50.0F};
    EXPECT_EQ(dragged(start, Handle::BottomRight, {200.0F, 60.0F}, 5.0F),
              (Bounds{0.0F, 0.0F, 200.0F, 100.0F}));
    EXPECT_EQ(dragged(start, Handle::TopLeft, {50.0F, 40.0F}, 5.0F),
              (Bounds{50.0F, 25.0F, 100.0F, 50.0F}));
    EXPECT_EQ(dragged(start, Handle::Right, {150.0F, 999.0F}, 5.0F),
              (Bounds{0.0F, 0.0F, 150.0F, 50.0F}));
    // Pulled past the other side: it stops at the smallest size instead of turning over.
    EXPECT_EQ(dragged(start, Handle::Left, {400.0F, 0.0F}, 5.0F),
              (Bounds{95.0F, 0.0F, 100.0F, 50.0F}));
    EXPECT_EQ(dragged(start, Handle::BottomRight, {-50.0F, -50.0F}, 5.0F),
              (Bounds{0.0F, 0.0F, 10.0F, 5.0F}));
}

class BoardCanvasSelectionTest : public ::testing::Test {
  protected:
    void SetUp() override {
        canvas_.setParentItem(window_.contentItem());
        canvas_.setSize(QSizeF(200, 200));
        window_.resize(200, 200);
        window_.show();
        ASSERT_TRUE(QTest::qWaitForWindowExposed(&window_));
        canvas_.setPenWidth(2.0);
    }

    void drag(QPoint from, QPoint to, Qt::KeyboardModifiers modifiers = {}) {
        QTest::mousePress(&window_, Qt::LeftButton, modifiers, from);
        QTest::mouseMove(&window_, (from + to) / 2);
        QTest::mouseRelease(&window_, Qt::LeftButton, modifiers, to);
    }

    void draw(QPoint from, QPoint to) {
        canvas_.setTool(BoardCanvas::Tool::Pen);
        drag(from, to);
        canvas_.setTool(BoardCanvas::Tool::Select);
    }

    [[nodiscard]] const std::vector<Stroke> &strokes() const { return canvas_.board().strokes(); }

    QQuickWindow window_;
    BoardCanvas canvas_;
};

TEST_F(BoardCanvasSelectionTest, AClickChoosesAStrokeAndADragMovesItAsOneUndoStep) {
    draw({20, 20}, {60, 20});
    QSignalSpy changed(&canvas_, &BoardCanvas::selectionChanged);
    EXPECT_TRUE(canvas_.selectionFrame().isNull());
    drag({40, 20}, {40, 80});
    EXPECT_GT(changed.count(), 0);
    ASSERT_EQ(strokes().size(), 1U);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().x, 20.0F);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().y, 80.0F);
    EXPECT_FLOAT_EQ(strokes()[0].points().back().y, 80.0F);
    EXPECT_TRUE(canvas_.selectionFrame().contains(QPointF(40, 80))); // still chosen, there
    canvas_.undo();
    ASSERT_EQ(strokes().size(), 1U);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().y, 20.0F);
    QTest::qWait(20); // the board announced the undo: what was chosen is no longer there
    EXPECT_TRUE(canvas_.selectionFrame().isNull());
}

TEST_F(BoardCanvasSelectionTest, ARectangleChoosesWhatLiesInsideAndDeleteRemovesIt) {
    draw({20, 20}, {60, 20});
    draw({20, 100}, {180, 100});
    drag({5, 5}, {80, 120}); // all of the first stroke, part of the second
    ASSERT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{0}));
    EXPECT_TRUE(canvas_.selectionBand().isNull());
    drag({100, 100}, {100, 100}, Qt::ShiftModifier); // Shift adds the stroke clicked
    EXPECT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{0, 1}));
    drag({150, 180}, {151, 181}); // a click on nothing lets go
    EXPECT_TRUE(canvas_.selection().empty());
    drag({5, 5}, {80, 40});
    canvas_.deleteSelection();
    ASSERT_EQ(strokes().size(), 1U);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().y, 100.0F);
    EXPECT_TRUE(canvas_.selection().empty());
    canvas_.undo();
    EXPECT_EQ(strokes().size(), 2U);
}

TEST_F(BoardCanvasSelectionTest, ACornerResizesInProportionAndThickensTheLine) {
    draw({20, 20}, {60, 60});
    drag({40, 40}, {40, 40});
    const QRectF frame = canvas_.selectionFrame(); // the stroke's 19..61 and some padding
    EXPECT_NEAR(frame.left(), 13.0, 0.01);
    EXPECT_NEAR(frame.right(), 67.0, 0.01);
    const QPoint corner = frame.bottomRight().toPoint();
    drag(corner, corner + QPoint(42, 42)); // 42 wide becomes 84
    ASSERT_EQ(strokes().size(), 1U);
    EXPECT_NEAR(strokes()[0].width(), 4.0F, 0.01F);
    EXPECT_NEAR(strokes()[0].points().front().x, 21.0F, 0.01F);
    EXPECT_NEAR(strokes()[0].points().back().x, 101.0F, 0.01F);
    EXPECT_NEAR(strokes()[0].points().back().y, 101.0F, 0.01F);
    canvas_.setTool(BoardCanvas::Tool::Pen); // another tool lets go of the selection
    EXPECT_TRUE(canvas_.selectionFrame().isNull());
}

TEST_F(BoardCanvasSelectionTest, AColourRecoloursAndArrowsNudgeWhatIsChosen) {
    draw({20, 20}, {60, 20});
    const std::uint32_t drawn = strokes()[0].argb();
    canvas_.setPenColor(Qt::red); // nothing is chosen: only the pen changes
    EXPECT_EQ(strokes()[0].argb(), drawn);
    drag({40, 20}, {40, 20});
    canvas_.setPenColor(Qt::red); // the current colour again: what is chosen takes it
    ASSERT_EQ(strokes().size(), 1U);
    EXPECT_EQ(strokes()[0].argb(), QColor(Qt::red).rgba());
    EXPECT_EQ(canvas_.selection().indices.size(), 1U);
    canvas_.nudgeSelection(10.0, -5.0);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().x, 30.0F);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().y, 15.0F);
    canvas_.undo(); // the nudge
    canvas_.undo(); // the colour
    EXPECT_EQ(strokes()[0].argb(), drawn);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().x, 20.0F);
    canvas_.setReadOnly(true);
    canvas_.nudgeSelection(10.0, 0.0);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().x, 20.0F);
}

TEST_F(BoardCanvasSelectionTest, ShiftClickingAChosenStrokeDoesNotChooseItTwice) {
    draw({20, 20}, {60, 20});
    draw({20, 60}, {60, 60});
    drag({40, 20}, {40, 20});
    drag({40, 60}, {40, 60}, Qt::ShiftModifier);
    drag({40, 20}, {40, 20}, Qt::ShiftModifier);
    EXPECT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{0, 1}));
}

TEST_F(BoardCanvasSelectionTest, DeletingLetsGoWhenTheBoardChangedUnderTheSelection) {
    draw({20, 20}, {60, 20});
    draw({20, 60}, {60, 60});
    drag({40, 60}, {40, 60});
    ASSERT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{1}));
    canvas_.document()->board().removeStrokes(
        std::vector<std::size_t>{0}); // as a peer would, before the canvas hears of it
    canvas_.deleteSelection();
    EXPECT_EQ(strokes().size(), 1U); // the stroke now at that place is another one's
    EXPECT_TRUE(canvas_.selection().empty());
}

TEST_F(BoardCanvasSelectionTest, PicturesArePlacedToFitThenMovedAndDeletedLikeStrokes) {
    ASSERT_TRUE(canvas_.placePicture(QStringLiteral("ab12"), 400, 300, QPointF(100, 100)));
    ASSERT_EQ(canvas_.board().pictures().size(), 1U);
    EXPECT_EQ(canvas_.board().pictures()[0].bounds(), (Bounds{20.0F, 40.0F, 180.0F, 160.0F}));
    EXPECT_EQ(canvas_.tool(), BoardCanvas::Tool::Select);
    EXPECT_FALSE(canvas_.selectionFrame().isNull());
    drag({100, 100}, {110, 90});
    EXPECT_EQ(canvas_.board().pictures()[0].bounds(), (Bounds{30.0F, 30.0F, 190.0F, 150.0F}));
    canvas_.clearSelection();
    drag({100, 100}, {100, 100}); // a click on the picture chooses it again
    ASSERT_EQ(canvas_.selection().pictures.size(), 1U);
    canvas_.deleteSelection();
    EXPECT_TRUE(canvas_.board().pictures().empty());
    canvas_.setReadOnly(true);
    EXPECT_FALSE(canvas_.placePicture(QStringLiteral("ab12"), 400, 300, QPointF(100, 100)));
    canvas_.setReadOnly(false);
    EXPECT_FALSE(canvas_.placePicture(QString(), 400, 300, QPointF(100, 100)));
}

} // namespace
} // namespace peerchalk
