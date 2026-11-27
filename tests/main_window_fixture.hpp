#pragma once

#include "ui/library.hpp"

#include <QList>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <gtest/gtest.h>

namespace peerchalk {

// Every item under root with the given objectName, in tree order. Repeater delegates have
// no QObject parent, so findChild misses them: this walks the item tree instead.
inline void findItems(QQuickItem *root, const QString &name, QList<QQuickItem *> &found) {
    if (root->objectName() == name)
        found.append(root);
    for (QQuickItem *child : root->childItems())
        findItems(child, name, found);
}

inline QQuickItem *findItem(QQuickItem *root, const QString &name) {
    QList<QQuickItem *> found;
    findItems(root, name, found);
    return found.isEmpty() ? nullptr : found.front();
}

// Loads the whole app with its data in a fresh temporary folder.
class MainWindowTest : public ::testing::Test {
  protected:
    void SetUp() override {
        ASSERT_TRUE(dataDir_.isValid());
        qputenv("PEERCHALK_DATA_DIR", dataDir_.path().toUtf8());
        QObject::connect(&engine_, &QQmlEngine::warnings,
                         [this](const QList<QQmlError> &list) { warnings_.append(list); });
        engine_.loadFromModule("PeerChalk", "Main");
        ASSERT_EQ(engine_.rootObjects().size(), 1);
        window_ = qobject_cast<QQuickWindow *>(engine_.rootObjects().front());
        ASSERT_NE(window_, nullptr);
        ASSERT_TRUE(QTest::qWaitForWindowExposed(window_));
        library_ = engine_.singletonInstance<Library *>("PeerChalk", "Library");
        ASSERT_NE(library_, nullptr);
    }

    void TearDown() override { qunsetenv("PEERCHALK_DATA_DIR"); }

    [[nodiscard]] QQuickItem *item(const char *name) const {
        return window_->findChild<QQuickItem *>(QString::fromLatin1(name));
    }

    // Creates a project and a board in it, opens the board and returns its page.
    QQuickItem *openNewBoard(bool pages = false) {
        library_->createProject(QStringLiteral("Project"));
        const QString boardId =
            pages ? library_->createPageBoard(QStringLiteral("Board"), "A4", false, "ruled")
                  : library_->createBoard(QStringLiteral("Board"));
        QMetaObject::invokeMethod(window_, "openBoard", Q_ARG(QString, boardId));
        QQuickItem *page = nullptr;
        // Wait for the page to exist and the stack to finish its transition; the stack
        // ignores input while it is busy.
        EXPECT_TRUE(QTest::qWaitFor([&] {
            page = item("boardPage");
            return page != nullptr && !item("stack")->property("busy").toBool();
        }));
        return page;
    }

    // True once the board page's side panel has finished sliding fully into view.
    [[nodiscard]] bool panelOpen() const {
        const QQuickItem *panel = item("inspector");
        return panel != nullptr && panel->isVisible() &&
               qFuzzyCompare(panel->x() + panel->width(), item("boardPage")->width());
    }

    [[nodiscard]] bool panelHidden() const {
        const QQuickItem *panel = item("inspector");
        return panel != nullptr && !panel->isVisible();
    }

    QTemporaryDir dataDir_;
    QQmlApplicationEngine engine_;
    QList<QQmlError> warnings_;
    QQuickWindow *window_{nullptr};
    Library *library_{nullptr};
};

} // namespace peerchalk
