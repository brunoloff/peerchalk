#include "main_window_fixture.hpp"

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
