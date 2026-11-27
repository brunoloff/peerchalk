#include "main_window_fixture.hpp"

#include <QPointF>
#include <QVariantList>
#include <QVariantMap>

namespace peerchalk {
namespace {

QString firstColumnTitle(const QQuickItem *canvas) {
    return canvas->property("pageColumns").toList().front().toMap()["title"].toString();
}

TEST_F(MainWindowTest, DoubleClickingAColumnHeadingRenamesIt) {
    QQuickItem *page = openNewBoard(true);
    ASSERT_NE(page, nullptr);
    auto *canvas = page->findChild<QQuickItem *>(QStringLiteral("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    QQuickItem *heading = nullptr;
    ASSERT_TRUE(QTest::qWaitFor([&] {
        heading = findItem(page, QStringLiteral("headingControls"));
        return heading != nullptr && heading->isVisible() && heading->height() > 0;
    }));
    const QPointF center = heading->mapToScene({heading->width() / 2, heading->height() / 2});
    QTest::mouseDClick(window_, Qt::LeftButton, {}, center.toPoint());
    auto *dialog = window_->findChild<QObject *>(QStringLiteral("headingDialog"));
    ASSERT_NE(dialog, nullptr);
    ASSERT_TRUE(QTest::qWaitFor([&] { return dialog->property("opened").toBool(); }));
    dialog->setProperty("text", QStringLiteral("Proofs"));
    QMetaObject::invokeMethod(dialog, "accept");
    EXPECT_EQ(firstColumnTitle(canvas), QStringLiteral("Proofs"));
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(MainWindowTest, ReadOnlyColumnHeadingsOfferNoRename) {
    QQuickItem *page = openNewBoard(true);
    ASSERT_NE(page, nullptr);
    auto *canvas = page->findChild<QQuickItem *>(QStringLiteral("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    QQuickItem *heading = nullptr;
    ASSERT_TRUE(QTest::qWaitFor([&] {
        heading = findItem(page, QStringLiteral("headingControls"));
        return heading != nullptr && heading->isVisible();
    }));
    canvas->setProperty("readOnly", true);
    EXPECT_FALSE(heading->isVisible());
}

} // namespace
} // namespace peerchalk
