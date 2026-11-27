#include "main_window_fixture.hpp"

#include <QPointF>
#include <QVariantList>
#include <QVariantMap>

namespace peerchalk {
namespace {

void click(QQuickWindow *window, const QQuickItem *target) {
    const QPointF center = target->mapToScene({target->width() / 2, target->height() / 2});
    QTest::mouseClick(window, Qt::LeftButton, {}, center.toPoint());
}

// The role button of that name that you may press: the one on the other person's row.
QQuickItem *allowedButton(QQuickItem *root, const char *name) {
    QList<QQuickItem *> buttons;
    findItems(root, QString::fromLatin1(name), buttons);
    for (QQuickItem *button : buttons)
        if (button->isVisible() && button->property("allowed").toBool())
            return button;
    return nullptr;
}

QString roleOf(Library &library, const QString &boardId, const QString &key) {
    for (const QVariant &entry : library.boardPeople(boardId))
        if (entry.toMap()["key"].toString() == key)
            return entry.toMap()["role"].toString();
    return {};
}

class AccessSettingsTest : public MainWindowTest {
  protected:
    // Opens the settings of a new board that Bob is a member of.
    QObject *openBoardSettings() {
        library_->createProject(QStringLiteral("Project"));
        boardId_ = library_->createBoard(QStringLiteral("Board"));
        EXPECT_TRUE(library_->addContact(bob_.contactCode()));
        library_->setBoardRole(boardId_, bob_.userKey(), QStringLiteral("member"));
        QQuickItem *cog = nullptr;
        EXPECT_TRUE(QTest::qWaitFor([&] {
            cog = findItem(window_->contentItem(), QStringLiteral("boardSettings"));
            return cog != nullptr && cog->isVisible() && cog->width() > 0;
        }));
        if (cog == nullptr)
            return nullptr;
        click(window_, cog);
        auto *dialog = window_->findChild<QObject *>(QStringLiteral("accessSettingsDialog"));
        EXPECT_TRUE(dialog != nullptr &&
                    QTest::qWaitFor([&] { return dialog->property("opened").toBool(); }));
        return dialog;
    }

    // Presses the named role button on Bob's row; returns the dialog that asks first.
    QObject *press(const char *button, const char *confirmation) {
        QQuickItem *target = nullptr;
        EXPECT_TRUE(QTest::qWaitFor([&] {
            target = allowedButton(window_->contentItem(), button);
            return target != nullptr;
        }));
        if (target == nullptr)
            return nullptr;
        click(window_, target);
        auto *ask = window_->findChild<QObject *>(QString::fromLatin1(confirmation));
        EXPECT_TRUE(ask != nullptr &&
                    QTest::qWaitFor([&] { return ask->property("opened").toBool(); }));
        return ask;
    }

    QTemporaryDir bobDir_;
    Library bob_{bobDir_.path()};
    QString boardId_;
};

TEST_F(AccessSettingsTest, RemovingSomeoneAsksFirst) {
    QObject *dialog = openBoardSettings();
    ASSERT_NE(dialog, nullptr);
    QObject *ask = press("removeAccess", "removeAccessDialog");
    ASSERT_NE(ask, nullptr);
    EXPECT_EQ(roleOf(*library_, boardId_, bob_.userKey()), QStringLiteral("member"));
    QMetaObject::invokeMethod(ask, "accept");
    EXPECT_EQ(roleOf(*library_, boardId_, bob_.userKey()), QStringLiteral("none"));
    for (const QQmlError &warning : warnings_)
        ADD_FAILURE() << warning.toString().toStdString();
}

TEST_F(AccessSettingsTest, HandingOverTheAdminRoleCanBeCancelled) {
    QObject *dialog = openBoardSettings();
    ASSERT_NE(dialog, nullptr);
    QObject *ask = press("makeAdmin", "makeAdminDialog");
    ASSERT_NE(ask, nullptr);
    QMetaObject::invokeMethod(ask, "reject");
    EXPECT_EQ(library_->boardRole(boardId_), QStringLiteral("admin"));
    EXPECT_EQ(roleOf(*library_, boardId_, bob_.userKey()), QStringLiteral("member"));
}

TEST_F(AccessSettingsTest, MakingSomeoneAnOwnerDoesNotAsk) {
    QObject *dialog = openBoardSettings();
    ASSERT_NE(dialog, nullptr);
    QQuickItem *owner = allowedButton(window_->contentItem(), "makeOwner");
    ASSERT_NE(owner, nullptr);
    click(window_, owner);
    EXPECT_EQ(roleOf(*library_, boardId_, bob_.userKey()), QStringLiteral("owner"));
    EXPECT_TRUE(allowedButton(window_->contentItem(), "makeOwner") == nullptr); // now current
}

} // namespace
} // namespace peerchalk
