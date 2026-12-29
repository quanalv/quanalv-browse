#include "TabPinManager.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QMenu>
#include <QTabBar>
#include <QTabWidget>
#include <QWebEngineView>

TabPinManager::TabPinManager(QTabWidget *tabs, QObject *parent)
    : QObject(parent), m_tabs(tabs) {
    if (!m_tabs) {
        return;
    }

    m_tabs->setMovable(true);

    if (QTabBar *bar = m_tabs->tabBar()) {
        bar->setMovable(true);
        bar->setContextMenuPolicy(Qt::CustomContextMenu);
        bar->installEventFilter(this);
        connect(bar, &QTabBar::customContextMenuRequested,
                this, &TabPinManager::showPinContextMenu);
        connect(bar, &QTabBar::tabMoved, this, [this](int, int) {
            enforcePinnedOrder();
        });
    }
}

bool TabPinManager::isPinnedWidget(QWidget *widget) const {
    return widget && m_pinned.contains(widget);
}

bool TabPinManager::isPinned(int index) const {
    if (!m_tabs || index < 0 || index >= m_tabs->count()) {
        return false;
    }
    return isPinnedWidget(m_tabs->widget(index));
}

int TabPinManager::pinnedCount() const {
    if (!m_tabs) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (isPinnedWidget(m_tabs->widget(i))) {
            ++count;
        }
    }
    return count;
}

void TabPinManager::togglePinned(int index) {
    setPinned(index, !isPinned(index));
}

void TabPinManager::setPinned(int index, bool pinned) {
    if (!m_tabs || index < 0 || index >= m_tabs->count()) {
        return;
    }
    QWidget *widget = m_tabs->widget(index);
    if (!widget) {
        return;
    }

    const bool currentlyPinned = isPinnedWidget(widget);
    if (currentlyPinned == pinned) {
        return;
    }

    QTabBar *bar = m_tabs->tabBar();
    if (!bar) {
        return;
    }

    if (pinned) {
        const int targetIndex = pinnedCount();
        m_pinned.insert(widget);
        connect(widget, &QObject::destroyed, this, [this, widget]() {
            m_pinned.remove(widget);
        });
        if (index != targetIndex) {
            m_reordering = true;
            bar->moveTab(index, targetIndex);
            m_reordering = false;
        }
    } else {
        m_pinned.remove(widget);
        const int targetIndex = pinnedCount();
        if (index != targetIndex && targetIndex < m_tabs->count()) {
            m_reordering = true;
            bar->moveTab(index, targetIndex);
            m_reordering = false;
        }
    }

    const int finalIndex = m_tabs->indexOf(widget);
    if (finalIndex >= 0) {
        updateTabAppearance(finalIndex);
    }
}

void TabPinManager::applyTitleForWidget(QWidget *widget, const QString &fullTitle) {
    if (!m_tabs || !widget) {
        return;
    }
    const int idx = m_tabs->indexOf(widget);
    if (idx < 0) {
        return;
    }
    const QString clean = fullTitle.trimmed().isEmpty()
        ? QStringLiteral("New Tab")
        : fullTitle.trimmed();

    if (isPinnedWidget(widget)) {
        m_tabs->setTabText(idx, QStringLiteral("[Pin] %1").arg(clean.left(10)));
        m_tabs->setTabToolTip(idx, QStringLiteral("Pinned: %1").arg(clean));
    } else {
        m_tabs->setTabText(idx, clean.left(24));
        m_tabs->setTabToolTip(idx, clean);
    }
}

void TabPinManager::updateTabAppearance(int index) {
    if (!m_tabs || index < 0 || index >= m_tabs->count()) {
        return;
    }
    QTabBar *bar = m_tabs->tabBar();
    QWidget *widget = m_tabs->widget(index);
    if (!bar || !widget) {
        return;
    }

    const bool pinned = isPinnedWidget(widget);
    if (QWidget *closeBtn = bar->tabButton(index, QTabBar::RightSide)) {
        closeBtn->setVisible(!pinned);
    }

    QString fullTitle;
    if (auto *view = qobject_cast<QWebEngineView *>(widget)) {
        fullTitle = view->title();
    } else {
        fullTitle = m_tabs->tabText(index);
        if (fullTitle.startsWith(QStringLiteral("[Pin] "))) {
            fullTitle.remove(0, 6);
        }
    }
    applyTitleForWidget(widget, fullTitle);
}

void TabPinManager::enforcePinnedOrder() {
    if (m_reordering || !m_tabs) {
        return;
    }
    QTabBar *bar = m_tabs->tabBar();
    if (!bar) {
        return;
    }

    m_reordering = true;
    int nextPinnedSlot = 0;
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (isPinnedWidget(m_tabs->widget(i))) {
            if (i != nextPinnedSlot) {
                bar->moveTab(i, nextPinnedSlot);
            }
            ++nextPinnedSlot;
        }
    }
    m_reordering = false;
}

bool TabPinManager::eventFilter(QObject *watched, QEvent *event) {
    if (m_tabs && watched == m_tabs->tabBar() && event->type() == QEvent::ContextMenu) {
        auto *ctx = static_cast<QContextMenuEvent *>(event);
        showPinContextMenu(ctx->pos());
        return true;
    }
    return QObject::eventFilter(watched, event);
}

void TabPinManager::showPinContextMenu(const QPoint &pos) {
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

    const bool pinned = isPinned(tabIndex);
    QMenu menu(bar);
    menu.setStyleSheet(QStringLiteral(
        "QMenu { background: #FFFFFF; color: #0F172A; border: 1px solid #CBD5E1; "
        "border-radius: 0px; padding: 4px; }"
        "QMenu::item { padding: 6px 18px; border-radius: 0px; }"
        "QMenu::item:selected { background: #102542; color: #FFFFFF; }"
    ));

    QAction *pinAct = menu.addAction(
        pinned ? QStringLiteral("Unpin Tab") : QStringLiteral("Pin Tab")
    );
    QAction *chosen = menu.exec(bar->mapToGlobal(pos));
    if (chosen == pinAct) {
        togglePinned(tabIndex);
    }
}
