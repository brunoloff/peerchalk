#include "main_window_fixture.hpp"

#include <QAbstractItemModel>
#include <QPointF>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <utility>
#include <vector>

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

TEST_F(MainWindowTest, ChosenPagesMoveAndDeleteTogether) {
    QQuickItem *page = openNewBoard(true);
    ASSERT_NE(page, nullptr);
    auto *canvas = page->findChild<QQuickItem *>(QStringLiteral("boardCanvas"));
    ASSERT_NE(canvas, nullptr);
    const QString column =
        canvas->property("pageColumns").toList().front().toMap()["columnId"].toString();
    for (int i = 0; i < 2; ++i)
        QMetaObject::invokeMethod(canvas, "addPage", Q_ARG(QString, column),
                                  Q_ARG(QString, QString()));
    // The pages from the top down; every page is brought into view so that all are listed.
    const auto pageIds = [&] {
        QMetaObject::invokeMethod(canvas, "fitContent");
        auto *items = canvas->property("pageItems").value<QAbstractItemModel *>();
        const QHash<int, QByteArray> roles = items->roleNames();
        std::vector<std::pair<double, QString>> placed;
        for (int row = 0; row < items->rowCount(); ++row) {
            const QModelIndex index = items->index(row, 0);
            if (index.data(roles.key("kind")).toString() == QStringLiteral("page"))
                placed.emplace_back(index.data(roles.key("itemY")).toDouble(),
                                    index.data(roles.key("itemId")).toString());
        }
        std::ranges::sort(placed);
        QStringList ids;
        for (const auto &[y, id] : placed)
            ids.append(id);
        return ids;
    };
    const QStringList before = pageIds();
    ASSERT_EQ(before.size(), 3);
    QQuickItem *bar = item("pageSelectionBar");
    ASSERT_NE(bar, nullptr);
    EXPECT_FALSE(bar->isVisible());
    // The boxes beside the pages, from the top down; they show under the pointer.
    QList<QQuickItem *> boxes;
    findItems(page, QStringLiteral("pageSelectBox"), boxes);
    ASSERT_EQ(boxes.size(), 3);
    std::ranges::sort(boxes, {}, [](QQuickItem *box) { return box->mapToScene({0, 0}).y(); });
    const auto click = [&](QQuickItem *box, Qt::KeyboardModifiers modifiers) {
        const QPoint at = box->mapToScene(QPointF(box->width() / 2, box->height() / 2)).toPoint();
        QTest::mouseMove(window_, at);
        ASSERT_TRUE(QTest::qWaitFor([&] { return box->isVisible(); }));
        QTest::mouseClick(window_, Qt::LeftButton, modifiers, at);
    };
    click(boxes[0], Qt::NoModifier);
    EXPECT_EQ(canvas->property("selectedPages").toStringList(), QStringList{before[0]});
    click(boxes[2], Qt::ShiftModifier); // Shift: every page from the first to this one
    EXPECT_EQ(canvas->property("selectedPages").toStringList().size(), 3);
    click(boxes[0], Qt::NoModifier); // a second click lets a page go
    EXPECT_EQ(canvas->property("selectedPages").toStringList().size(), 2);
    EXPECT_EQ(canvas->property("selectedPages").toStringList().size(), 2);
    EXPECT_TRUE(bar->isVisible());
    QTest::keyClick(window_, Qt::Key_Up, Qt::AltModifier);
    EXPECT_EQ(pageIds(), (QStringList{before[1], before[2], before[0]}));
    QTest::keyClick(window_, Qt::Key_Delete); // two pages: asks first
    auto *ask = window_->findChild<QObject *>(QStringLiteral("deletePagesDialog"));
    ASSERT_NE(ask, nullptr);
    ASSERT_TRUE(QTest::qWaitFor([&] { return ask->property("opened").toBool(); }));
    EXPECT_EQ(pageIds().size(), 3);
    QMetaObject::invokeMethod(ask, "accept");
    EXPECT_EQ(pageIds(), QStringList{before[0]});
    EXPECT_TRUE(canvas->property("selectedPages").toStringList().isEmpty()); // they are gone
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
