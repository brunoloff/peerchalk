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

} // namespace
} // namespace peerchalk
