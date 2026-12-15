#include "board/board_pages.hpp"
#include "ui/board_canvas.hpp"
#include "ui/selection_clipboard.hpp"

#include <QClipboard>
#include <QGuiApplication>
#include <QImage>
#include <QQuickWindow>
#include <QTest>

#include <gtest/gtest.h>

namespace peerchalk {
namespace {

Stroke strokeAt(float x, float y) {
    Stroke stroke(0xFF102030U, 2.0F);
    stroke.addPoint({x, y, 1.0F});
    stroke.addPoint({x + 10.0F, y + 5.0F, 0.5F});
    return stroke;
}

Picture pictureAt(float x, float y) {
    Picture picture;
    picture.blob = "ab12";
    picture.x = x;
    picture.y = y;
    picture.width = 100.0F;
    picture.height = 50.0F;
    return picture;
}

TEST(SelectionClipboard, KeepsStrokesAndPicturesAndRefusesAnythingElse) {
    const CopiedSelection copied{{strokeAt(1.0F, 2.0F), strokeAt(30.0F, 40.0F)},
                                 {pictureAt(5.0F, 6.0F)}};
    const QByteArray data = encodeSelection(copied);
    const std::optional<CopiedSelection> read = decodeSelection(data);
    ASSERT_TRUE(read.has_value());
    ASSERT_EQ(read->strokes.size(), 2U);
    EXPECT_EQ(read->strokes[1].argb(), 0xFF102030U);
    EXPECT_FLOAT_EQ(read->strokes[1].points()[1].y, 45.0F);
    ASSERT_EQ(read->pictures.size(), 1U);
    EXPECT_EQ(read->pictures[0].blob, "ab12");
    EXPECT_EQ(read->pictures[0].bounds(), (Bounds{5.0F, 6.0F, 105.0F, 56.0F}));
    EXPECT_FALSE(decodeSelection({}).has_value());
    EXPECT_FALSE(decodeSelection("not a selection at all").has_value());
    EXPECT_FALSE(decodeSelection(data.left(data.size() - 3)).has_value()); // cut short
    EXPECT_FALSE(decodeSelection(data + "x").has_value());
    CopiedSelection huge = copied;
    huge.pictures[0].width = Picture::maxSize * 2.0F; // a board would refuse it
    EXPECT_FALSE(decodeSelection(encodeSelection(huge)).has_value());
}

TEST(SelectionClipboard, IsFoundByItsNameWhereOnlyTextSurvives) {
    QClipboard *clipboard = QGuiApplication::clipboard();
    copyToClipboard({{strokeAt(1.0F, 2.0F)}, {}});
    ASSERT_TRUE(copiedSelection().has_value());
    clipboard->setText(clipboard->text()); // as a browser keeps it: the text alone
    ASSERT_TRUE(copiedSelection().has_value());
    EXPECT_EQ(copiedSelection()->strokes.size(), 1U);
    clipboard->setText(QStringLiteral("something copied later"));
    EXPECT_FALSE(copiedSelection().has_value());
    // A browser that refused the write still shows what was there before: the copy stands,
    // unless that is a picture.
    ASSERT_TRUE(copiedSelectionIn(clipboard->mimeData(), true).has_value());
    QImage image(4, 4, QImage::Format_RGB32);
    image.fill(Qt::red);
    clipboard->setImage(image);
    EXPECT_FALSE(copiedSelectionIn(clipboard->mimeData(), true).has_value());
}

class BoardCanvasClipboardTest : public ::testing::Test {
  protected:
    void SetUp() override {
        canvas_.setParentItem(window_.contentItem());
        canvas_.setSize(QSizeF(200, 200));
        window_.resize(200, 200);
        window_.show();
        ASSERT_TRUE(QTest::qWaitForWindowExposed(&window_));
        canvas_.setPenWidth(2.0);
    }

    void drag(QPoint from, QPoint to) {
        QTest::mousePress(&window_, Qt::LeftButton, {}, from);
        QTest::mouseMove(&window_, (from + to) / 2);
        QTest::mouseRelease(&window_, Qt::LeftButton, {}, to);
    }

    [[nodiscard]] const std::vector<Stroke> &strokes() const { return canvas_.board().strokes(); }

    QQuickWindow window_;
    BoardCanvas canvas_;
};

TEST_F(BoardCanvasClipboardTest, CopyAndPastePutACopyAroundThePositionAsOneUndoStep) {
    canvas_.setTool(BoardCanvas::Tool::Pen);
    drag({20, 20}, {60, 20});
    canvas_.setTool(BoardCanvas::Tool::Select);
    drag({40, 20}, {40, 20}); // a click chooses the stroke
    canvas_.copySelection();
    canvas_.setTool(BoardCanvas::Tool::Pen);
    ASSERT_TRUE(canvas_.pasteSelection(QPointF(100, 100)));
    ASSERT_EQ(strokes().size(), 2U);
    EXPECT_FLOAT_EQ(strokes()[0].points().front().x, 20.0F); // the original stays
    EXPECT_FLOAT_EQ(strokes()[1].points().front().x, 80.0F);
    EXPECT_FLOAT_EQ(strokes()[1].points().back().x, 120.0F);
    EXPECT_FLOAT_EQ(strokes()[1].points().front().y, 100.0F);
    EXPECT_EQ(canvas_.tool(), BoardCanvas::Tool::Select); // the copy is chosen, ready to move
    EXPECT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{1}));
    ASSERT_TRUE(canvas_.pasteSelection(QPointF(100, 100))); // again: a step away
    ASSERT_EQ(strokes().size(), 3U);
    EXPECT_FLOAT_EQ(strokes()[2].points().front().x, 96.0F);
    EXPECT_FLOAT_EQ(strokes()[2].points().front().y, 116.0F);
    canvas_.undo();
    EXPECT_EQ(strokes().size(), 2U);
}

TEST_F(BoardCanvasClipboardTest, CutRemovesAndPasteBringsBackStrokesAndPictures) {
    canvas_.setTool(BoardCanvas::Tool::Pen);
    drag({20, 20}, {60, 20});
    ASSERT_TRUE(canvas_.placePicture(QStringLiteral("ab12"), 40, 30, QPointF(100, 100)));
    canvas_.selectAll();
    canvas_.cutSelection();
    EXPECT_TRUE(strokes().empty());
    EXPECT_TRUE(canvas_.board().pictures().empty());
    EXPECT_TRUE(canvas_.selection().empty());
    canvas_.setReadOnly(true);
    EXPECT_FALSE(canvas_.pasteSelection(QPointF(100, 100)));
    canvas_.setReadOnly(false);
    ASSERT_TRUE(canvas_.pasteSelection(QPointF(100, 100)));
    ASSERT_EQ(strokes().size(), 1U);
    ASSERT_EQ(canvas_.board().pictures().size(), 1U);
    EXPECT_EQ(canvas_.board().pictures()[0].blob, "ab12");
    EXPECT_FLOAT_EQ(canvas_.board().pictures()[0].width, 40.0F);
    EXPECT_EQ(canvas_.selection().pictures.size(), 1U);
    canvas_.undo(); // strokes and pictures together
    EXPECT_TRUE(strokes().empty());
    EXPECT_TRUE(canvas_.board().pictures().empty());
    QGuiApplication::clipboard()->setText(QStringLiteral("no selection here"));
    EXPECT_FALSE(canvas_.pasteSelection(QPointF(100, 100)));
    canvas_.clearSelection();
    canvas_.copySelection(); // nothing chosen: the clipboard is left alone
    EXPECT_EQ(QGuiApplication::clipboard()->text(), QStringLiteral("no selection here"));
}

class BoardCanvasPageMovesTest : public ::testing::Test {
  protected:
    void SetUp() override {
        BoardPages &pages = document_.board().pages();
        pages.start(paperA4, "Notes");
        pages.insertItem(pages.columns().at(0).id, "", ColumnItemKind::Page);
        first_ = pages.columns().at(0).items.at(0).id;
        second_ = pages.columns().at(0).items.at(1).id;
        canvas_.setParentItem(window_.contentItem());
        canvas_.setSize(QSizeF(900, 700));
        canvas_.setDocument(&document_);
        window_.resize(900, 700);
        window_.show();
        ASSERT_TRUE(QTest::qWaitForWindowExposed(&window_));
        canvas_.fitContent(); // both pages in view
    }

    // Where a point of a page is on screen.
    [[nodiscard]] QPoint screen(const std::string &page, float x, float y) const {
        const Bounds bounds = canvas_.pageMap().page(page)->bounds;
        return canvas_.toScreen(QPointF(bounds.left + x, bounds.top + y)).toPoint();
    }

    void drag(QPoint from, QPoint to) {
        QTest::mousePress(&window_, Qt::LeftButton, {}, from);
        QTest::mouseMove(&window_, (from + to) / 2);
        QTest::mouseRelease(&window_, Qt::LeftButton, {}, to);
    }

    [[nodiscard]] const std::vector<Stroke> &strokes(const std::string &page) {
        return document_.board().pages().strokes(page);
    }

    QQuickWindow window_;
    BoardDocument document_;
    BoardCanvas canvas_;
    std::string first_;
    std::string second_;
};

TEST_F(BoardCanvasPageMovesTest, ASelectionDraggedToAnotherPageMovesThere) {
    const float reach =
        3.0F / static_cast<float>(canvas_.zoom()); // what a pixel or two on screen may differ
    drag(screen(first_, 100.0F, 200.0F), screen(first_, 300.0F, 200.0F));
    ASSERT_EQ(strokes(first_).size(), 1U);
    canvas_.setTool(BoardCanvas::Tool::Select);
    drag(screen(first_, 200.0F, 200.0F), screen(second_, 200.0F, 400.0F));
    EXPECT_TRUE(strokes(first_).empty());
    ASSERT_EQ(strokes(second_).size(), 1U);
    EXPECT_NEAR(strokes(second_)[0].points().front().x, 100.0F, reach);
    EXPECT_NEAR(strokes(second_)[0].points().front().y, 400.0F, reach);
    EXPECT_EQ(canvas_.selection().page, second_); // still chosen, on its new page
    EXPECT_EQ(canvas_.selection().indices, (std::vector<std::size_t>{0}));
    canvas_.undo(); // one step takes it back
    ASSERT_EQ(strokes(first_).size(), 1U);
    EXPECT_NEAR(strokes(first_)[0].points().front().y, 200.0F, reach);
    EXPECT_TRUE(strokes(second_).empty());
}

TEST_F(BoardCanvasPageMovesTest, DroppedBesideThePagesItStaysAndPicturesMoveToo) {
    const float reach = 3.0F / static_cast<float>(canvas_.zoom());
    drag(screen(first_, 100.0F, 200.0F), screen(first_, 300.0F, 200.0F));
    canvas_.setTool(BoardCanvas::Tool::Select);
    drag(screen(first_, 200.0F, 200.0F), screen(first_, -900.0F, 200.0F)); // far off the page
    ASSERT_EQ(strokes(first_).size(), 1U);
    EXPECT_NEAR(strokes(first_)[0].points().front().x, 100.0F, reach);
    ASSERT_TRUE(canvas_.placePicture(QStringLiteral("ab12"), 200, 100, screen(first_, 400, 600)));
    drag(screen(first_, 400.0F, 600.0F), screen(second_, 300.0F, 500.0F));
    ASSERT_EQ(document_.board().pictures().size(), 1U);
    const Picture moved = document_.board().pictures()[0];
    EXPECT_EQ(moved.page, second_);
    EXPECT_NEAR(moved.x + moved.width / 2.0F, 300.0F, reach);
    EXPECT_NEAR(moved.y + moved.height / 2.0F, 500.0F, reach);
    EXPECT_EQ(canvas_.selection().pictures.size(), 1U);
    canvas_.copySelection();
    ASSERT_TRUE(canvas_.pasteSelection(screen(first_, 300.0F, 400.0F))); // onto the page there
    ASSERT_EQ(document_.board().pictures().size(), 2U);
    const Picture pasted = document_.board().pictures()[1];
    EXPECT_EQ(pasted.page, first_);
    EXPECT_NEAR(pasted.y + pasted.height / 2.0F, 400.0F, reach);
}

} // namespace
} // namespace peerchalk
