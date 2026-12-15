#include "main_window_fixture.hpp"
#include "ui/board_canvas.hpp"

#include <QClipboard>
#include <QDropEvent>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>
#include <QSignalSpy>

namespace peerchalk {
namespace {

// Drops files on the window at a position, as a file manager would.
void dropFiles(QQuickWindow *window, const QList<QUrl> &files, QPoint at) {
    QMimeData data;
    data.setUrls(files);
    QDragEnterEvent enter(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &enter);
    QDragMoveEvent move(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &move);
    QDropEvent drop(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &drop);
}

TEST_F(MainWindowTest, PicturesComeFromDroppedFilesAndTheClipboard) {
    window_->resize(1100, 760);
    QQuickItem *page = openNewBoard();
    ASSERT_NE(page, nullptr);
    auto *canvas = qobject_cast<BoardCanvas *>(item("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    QSignalSpy errors(library_, &Library::errorOccurred);
    QImage image(120, 80, QImage::Format_RGB32);
    image.fill(Qt::darkGreen);
    const QString file = dataDir_.filePath(QStringLiteral("dropped.png"));
    ASSERT_TRUE(image.save(file));
    const QPoint at(500, 400);
    dropFiles(window_, {QUrl::fromLocalFile(file)}, at);
    ASSERT_EQ(canvas->board().pictures().size(), 1U);
    const Picture dropped = canvas->board().pictures().front();
    EXPECT_FLOAT_EQ(dropped.width, 120.0F); // small enough to keep its size
    const QPointF centre = canvas->mapToScene(
        canvas->toScreen({dropped.x + dropped.width / 2.0F, dropped.y + dropped.height / 2.0F}));
    EXPECT_NEAR(centre.x(), at.x(), 1.0); // where it was dropped
    EXPECT_NEAR(centre.y(), at.y(), 1.0);
    EXPECT_EQ(canvas->tool(), BoardCanvas::Tool::Select); // chosen, ready to move
    EXPECT_EQ(canvas->selection().pictures.size(), 1U);

    QGuiApplication::clipboard()->setImage(image);
    QTest::keyClick(window_, Qt::Key_V, Qt::ControlModifier);
    EXPECT_EQ(canvas->board().pictures().size(), 2U);
    QGuiApplication::clipboard()->setText(QStringLiteral("no picture here"));
    QTest::keyClick(window_, Qt::Key_V, Qt::ControlModifier);
    EXPECT_EQ(canvas->board().pictures().size(), 2U);
    EXPECT_EQ(errors.count(), 0); // pasting something else is not an error

    const QString notes = dataDir_.filePath(QStringLiteral("notes.txt"));
    QFile text(notes);
    ASSERT_TRUE(text.open(QIODevice::WriteOnly));
    text.write("not a picture");
    text.close();
    dropFiles(window_, {QUrl::fromLocalFile(notes)}, at);
    EXPECT_EQ(canvas->board().pictures().size(), 2U);
    EXPECT_EQ(errors.count(), 1); // and says why
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(MainWindowTest, TheKeysCopyCutAndPasteWhatIsChosen) {
    window_->resize(1100, 760);
    ASSERT_NE(openNewBoard(), nullptr);
    auto *canvas = qobject_cast<BoardCanvas *>(item("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    QImage image(120, 80, QImage::Format_RGB32);
    image.fill(Qt::darkGreen);
    const QString file = dataDir_.filePath(QStringLiteral("copied.png"));
    ASSERT_TRUE(image.save(file));
    dropFiles(window_, {QUrl::fromLocalFile(file)}, QPoint(500, 400)); // and it is chosen
    ASSERT_EQ(canvas->board().pictures().size(), 1U);
    QTest::keyClick(window_, Qt::Key_C, Qt::ControlModifier);
    QTest::keyClick(window_, Qt::Key_V, Qt::ControlModifier);
    ASSERT_EQ(canvas->board().pictures().size(), 2U);
    EXPECT_EQ(canvas->board().pictures()[1].blob, canvas->board().pictures()[0].blob);
    EXPECT_NE(canvas->board().pictures()[1].id, canvas->board().pictures()[0].id);
    QTest::keyClick(window_, Qt::Key_X, Qt::ControlModifier); // the copy is the one chosen
    EXPECT_EQ(canvas->board().pictures().size(), 1U);
    QTest::keyClick(window_, Qt::Key_C, Qt::ControlModifier); // nothing chosen: nothing copied
    QTest::keyClick(window_, Qt::Key_V, Qt::ControlModifier);
    EXPECT_EQ(canvas->board().pictures().size(), 2U); // what was cut is still there to paste
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

} // namespace
} // namespace peerchalk
