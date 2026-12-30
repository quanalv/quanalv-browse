#include "TabShortcuts.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QTabBar>
#include <QTabWidget>
#include <QWebEngineView>

TabShortcuts::TabShortcuts(QWidget *host,
                           QTabWidget *tabs,
                           QLineEdit *addressBar,
                           OpenTabFn openTab,
                           CloseTabFn closeTab,
                           QObject *parent)
    : QObject(parent),
      m_host(host),
      m_tabs(tabs),
      m_addressBar(addressBar),
      m_openTab(std::move(openTab)),
      m_closeTab(std::move(closeTab)) {
    if (!m_host || !m_tabs) {
        return;
    }

    // Intercept shortcuts at application level (scoped to m_host->isActiveWindow())
    // so QWebEngineView's Chromium focus cannot swallow Ctrl+Tab / Ctrl+L / Ctrl+Shift+T.
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(this);
    }

    if (QTabBar *bar = m_tabs->tabBar()) {
        bar->setContextMenuPolicy(Qt::CustomContextMenu);
        bar->installEventFilter(this);
        connect(bar, &QTabBar::customContextMenuRequested,
                this, &TabShortcuts::showTabContextMenu);
    }
}

TabShortcuts::~TabShortcuts() {
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->removeEventFilter(this);
    }
}

bool TabShortcuts::eventFilter(QObject *watched, QEvent *event) {
    if (!m_host || !m_tabs) {
        return QObject::eventFilter(watched, event);
    }

    // Direct right-click context menu on tab bar
    if (watched == m_tabs->tabBar() && event->type() == QEvent::ContextMenu) {
        auto *ctx = static_cast<QContextMenuEvent *>(event);
        showTabContextMenu(ctx->pos());
        return true;
    }

    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) {
        return QObject::eventFilter(watched, event);
    }

    if (!m_host->isActiveWindow()) {
        return QObject::eventFilter(watched, event);
    }

    auto *keyEvent = static_cast<QKeyEvent *>(event);
    const Qt::KeyboardModifiers mods = keyEvent->modifiers();
    const bool hasCtrl = mods.testFlag(Qt::ControlModifier);
    const bool hasShift = mods.testFlag(Qt::ShiftModifier);
    const bool hasAlt = mods.testFlag(Qt::AltModifier);
    if (!hasCtrl || hasAlt) {
        return QObject::eventFilter(watched, event);
    }

    const int key = keyEvent->key();
    const bool isHandledShortcut =
        (key == Qt::Key_T) ||
        (key == Qt::Key_W && !hasShift) ||
        (key == Qt::Key_L && !hasShift) ||
        (key == Qt::Key_Tab) ||
        (key == Qt::Key_Backtab);

    if (!isHandledShortcut) {
        return QObject::eventFilter(watched, event);
    }

    // On ShortcutOverride, accept so Qt does not pass the key to WebEngine instead.
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }

    if (key == Qt::Key_T && !hasShift) {
        if (m_openTab) {
            m_openTab(QUrl());
        }
        return true;
    }
    if (key == Qt::Key_T && hasShift) {
        reopenLastClosedTab();
        return true;
    }
    if (key == Qt::Key_W && !hasShift) {
        if (m_closeTab && m_tabs->currentIndex() >= 0) {
            m_closeTab(m_tabs->currentIndex());
        }
        return true;
    }
    if (key == Qt::Key_L && !hasShift) {
        if (m_addressBar) {
            m_addressBar->setFocus(Qt::ShortcutFocusReason);
            m_addressBar->selectAll();
        }
        return true;
    }
    if (key == Qt::Key_Tab && !hasShift) {
        switchTabByOffset(1);
        return true;
    }
    if (key == Qt::Key_Backtab || (key == Qt::Key_Tab && hasShift)) {
        switchTabByOffset(-1);
        return true;
    }

    return QObject::eventFilter(watched, event);
}

void TabShortcuts::recordClosedTab(const QUrl &url) {
    if (url.isEmpty() || !url.isValid()) {
        return;
    }
    m_closedStack.push_back(url);
    if (m_closedStack.size() > kMaxClosedTabs) {
        m_closedStack.removeFirst();
    }
}

void TabShortcuts::reopenLastClosedTab() {
    if (m_closedStack.isEmpty() || !m_openTab) {
        return;
    }
    const QUrl url = m_closedStack.takeLast();
    m_openTab(url);
}

void TabShortcuts::switchTabByOffset(int delta) {
    if (!m_tabs) {
        return;
    }
    const int count = m_tabs->count();
    if (count <= 1) {
        return;
    }
    const int current = m_tabs->currentIndex();
    const int next = (current + delta + count) % count;
    m_tabs->setCurrentIndex(next);
}

void TabShortcuts::showTabContextMenu(const QPoint &pos) {
    if (!m_tabs) {
        return;
    }
    QTabBar *bar = m_tabs->tabBar();
    if (!bar) {
        return;
    }
    const int tabIndex = bar->tabAt(pos);
    if (tabIndex < 0) {
        return;
    }

    auto *view = qobject_cast<QWebEngineView *>(m_tabs->widget(tabIndex));

    QMenu menu(bar);
    menu.setStyleSheet(QStringLiteral(
        "QMenu { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; padding: 4px; }"
        "QMenu::item { padding: 6px 18px; border-radius: 4px; }"
        "QMenu::item:selected { background: #F3F4F6; color: #1F2937; }"
        "QMenu::item:disabled { color: #9CA3AF; }"
        "QMenu::separator { height: 1px; background: #E5E7EB; margin: 4px 8px; }"
    ));

    QAction *duplicateAct = menu.addAction(QStringLiteral("Duplicate"));
    QAction *reloadAct = menu.addAction(QStringLiteral("Reload"));
    menu.addSeparator();
    QAction *closeOthersAct = menu.addAction(QStringLiteral("Close Others"));
    QAction *closeRightAct = menu.addAction(QStringLiteral("Close to Right"));

    duplicateAct->setEnabled(view != nullptr && m_openTab != nullptr);
    reloadAct->setEnabled(view != nullptr);
    closeOthersAct->setEnabled(m_tabs->count() > 1 && m_closeTab != nullptr);
    closeRightAct->setEnabled(tabIndex < m_tabs->count() - 1 && m_closeTab != nullptr);

    QAction *chosen = menu.exec(bar->mapToGlobal(pos));
    if (!chosen) {
        return;
    }

    if (chosen == duplicateAct && view && m_openTab) {
        m_openTab(view->url());
    } else if (chosen == reloadAct && view) {
        view->reload();
    } else if (chosen == closeOthersAct && m_closeTab) {
        for (int i = m_tabs->count() - 1; i >= 0; --i) {
            if (i != tabIndex) {
                m_closeTab(i);
            }
        }
    } else if (chosen == closeRightAct && m_closeTab) {
        for (int i = m_tabs->count() - 1; i > tabIndex; --i) {
            m_closeTab(i);
        }
    }
}
