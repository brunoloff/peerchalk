#include "main_window_fixture.hpp"
#include "ui/board_canvas.hpp"

#include <QColor>

namespace peerchalk {
namespace {

TEST_F(MainWindowTest, NumberKeysChooseQuickColoursAndCtrlSetsThem) {
    QQuickItem *page = openNewBoard();
    ASSERT_NE(page, nullptr);
    auto *canvas = page->findChild<QQuickItem *>(QStringLiteral("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    QTest::keyClick(window_, Qt::Key_3);
    EXPECT_EQ(canvas->property("penColor").value<QColor>(), QColor(library_->quickColors()[2]));
    canvas->setProperty("penColor", QColor(QStringLiteral("#123456")));
    QTest::keyClick(window_, Qt::Key_5, Qt::ControlModifier);
    EXPECT_EQ(library_->quickColors()[4], QStringLiteral("#123456"));
    EXPECT_EQ(library_->quickColors()[2], QStringLiteral("#EA580C")); // the others stay
    QTest::keyClick(window_, Qt::Key_1);
    QTest::keyClick(window_, Qt::Key_5);
    EXPECT_EQ(canvas->property("penColor").value<QColor>(), QColor(QStringLiteral("#123456")));
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(MainWindowTest, DoubleClickingTheTitleRenamesTheBoard) {
    window_->resize(1280, 800);
    QQuickItem *page = openNewBoard();
    ASSERT_NE(page, nullptr);
    QQuickItem *label = findItem(page, QStringLiteral("boardTitle"));
    QQuickItem *field = findItem(page, QStringLiteral("boardTitleField"));
    auto *canvas = qobject_cast<BoardCanvas *>(item("boardCanvas"));
    ASSERT_TRUE(label != nullptr && field != nullptr && canvas != nullptr);
    const QString boardId = page->property("boardId").toString();
    const auto type = [&](const QString &name, Qt::Key last) {
        const QPoint at = label->mapToScene(QPointF(8, label->height() / 2)).toPoint();
        QTest::mouseDClick(window_, Qt::LeftButton, Qt::NoModifier, at);
        ASSERT_TRUE(QTest::qWaitFor([&] { return field->hasActiveFocus(); }));
        EXPECT_EQ(field->property("selectedText").toString(), library_->boardName(boardId));
        for (const QChar c : name)
            QTest::keyClick(window_, c.toLatin1());
        QTest::keyClick(window_, last);
        EXPECT_FALSE(field->isVisible());
    };
    const BoardCanvas::Tool tool = canvas->tool();
    type(QStringLiteral("Sums 1"), Qt::Key_Return); // "s" and "1" are typed, not shortcuts
    EXPECT_EQ(library_->boardName(boardId), QStringLiteral("Sums 1"));
    EXPECT_EQ(label->property("text").toString(), QStringLiteral("Sums 1"));
    EXPECT_EQ(page->property("boardName").toString(), QStringLiteral("Sums 1"));
    EXPECT_EQ(canvas->tool(), tool);
    type(QStringLiteral("Other"), Qt::Key_Escape); // Esc leaves the name
    EXPECT_EQ(library_->boardName(boardId), QStringLiteral("Sums 1"));
    type(QStringLiteral(" "), Qt::Key_Return); // nothing is not a name
    EXPECT_EQ(library_->boardName(boardId), QStringLiteral("Sums 1"));
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(MainWindowTest, TheSelectionToolOffersWhatARectangleSelects) {
    window_->resize(1280, 800);
    QQuickItem *page = openNewBoard();
    ASSERT_NE(page, nullptr);
    QQuickItem *mode = findItem(page, QStringLiteral("selectMode"));
    auto *canvas = qobject_cast<BoardCanvas *>(item("boardCanvas"));
    ASSERT_TRUE(mode != nullptr && canvas != nullptr);
    EXPECT_FALSE(mode->isVisible()); // the pen has no such choice
    QTest::keyClick(window_, Qt::Key_S);
    ASSERT_TRUE(mode->isVisible());
    EXPECT_FALSE(canvas->property("selectTouching").toBool());
    const auto click = [&](qreal share) {
        const QPointF at(mode->width() * share, mode->height() / 2);
        QTest::mouseClick(window_, Qt::LeftButton, Qt::NoModifier, mode->mapToScene(at).toPoint());
    };
    click(0.75);
    EXPECT_TRUE(canvas->property("selectTouching").toBool());
    click(0.25);
    EXPECT_FALSE(canvas->property("selectTouching").toBool());
    // With something chosen the colours show too, and the panel still fits the window.
    ASSERT_TRUE(canvas->placePicture(QStringLiteral("ab12"), 40, 30, QPointF(300, 300)));
    QQuickItem *map = findItem(page, QStringLiteral("panelNavigator"));
    ASSERT_NE(map, nullptr);
    QTest::qWait(50);
    EXPECT_TRUE(mode->isVisible());
    EXPECT_LE(map->mapToScene(QPointF(0, map->height())).y(), window_->height());
    EXPECT_GE(mode->mapToScene(QPointF(0, 0)).y(), 0.0);
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(MainWindowTest, TheHelpOverlayPointsAtTheToolsAndClosesOnEscape) {
    window_->resize(1280, 800);
    QQuickItem *page = openNewBoard();
    ASSERT_NE(page, nullptr);
    QQuickItem *help = findItem(page, QStringLiteral("helpOverlay"));
    ASSERT_NE(help, nullptr);
    EXPECT_FALSE(help->isVisible());
    QTest::keyClick(window_, Qt::Key_F1);
    EXPECT_TRUE(help->property("shown").toBool());
    QStringList titles;
    for (const QVariant &note : help->property("placed").toList())
        titles.append(note.toMap()["title"].toString());
    for (const char *expected : {"Select", "Pen", "Eraser", "Picture", "Undo", "Quick colours"})
        EXPECT_TRUE(titles.contains(QLatin1String(expected))) << expected;
    EXPECT_FALSE(titles.contains(QStringLiteral("Columns"))); // only page boards have them
    QQuickItem *select = findItem(page, QStringLiteral("tool5"));
    ASSERT_NE(select, nullptr);
    const QRectF pointedAt = help->property("placed").toList().at(1).toMap()["target"].toRectF();
    EXPECT_EQ(pointedAt.topLeft(), select->mapToItem(help, QPointF(0, 0)));
    QTest::keyClick(window_, Qt::Key_Escape);
    EXPECT_FALSE(help->property("shown").toBool());
    QTest::keyClick(window_, Qt::Key_S); // the keys it names work once it is closed
    auto *canvas = page->findChild<QQuickItem *>(QStringLiteral("boardCanvas"));
    EXPECT_EQ(canvas->property("tool").toInt(), 5);
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

} // namespace
} // namespace peerchalk
