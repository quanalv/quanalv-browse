#include "TabAudioController.h"
#include "ToolbarPolish.h"

#include <QPointer>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QWebEnginePage>
#include <QWebEngineView>

namespace TabAudioController {

void attach(QTabWidget *tabs, QWebEngineView *view) {
    if (!tabs || !view || !view->page()) {
        return;
    }

    QPointer<QTabWidget> safeTabs(tabs);
    QPointer<QWebEngineView> safeView(view);
    QPointer<QWebEnginePage> safePage(view->page());

    auto syncTabIndicator = [safeTabs, safeView, safePage]() {
        if (!safeTabs || !safeView || !safePage) {
            return;
        }
        QTabBar *bar = safeTabs->tabBar();
        if (!bar) {
            return;
        }
        const int idx = safeTabs->indexOf(safeView);
        if (idx < 0) {
            return;
        }

        const bool audible = safePage->recentlyAudible();
        const bool muted = safePage->isAudioMuted();

        if (!audible && !muted) {
            if (QWidget *existing = bar->tabButton(idx, QTabBar::LeftSide)) {
                bar->setTabButton(idx, QTabBar::LeftSide, nullptr);
                existing->deleteLater();
            }
            return;
        }

        auto *btn = qobject_cast<QToolButton *>(bar->tabButton(idx, QTabBar::LeftSide));
        if (!btn) {
            btn = new QToolButton(bar);
            btn->setAutoRaise(true);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setIconSize(QSize(14, 14));
            btn->setFixedSize(20, 20);
            btn->setStyleSheet(QStringLiteral(
                "QToolButton { background: transparent; border: none; border-radius: 0px; padding: 1px; }"
                "QToolButton:hover { background: #CBD5E1; }"
            ));
            QObject::connect(btn, &QToolButton::clicked, safeView, [safePage]() {
                if (safePage) {
                    safePage->setAudioMuted(!safePage->isAudioMuted());
                }
            });
            bar->setTabButton(idx, QTabBar::LeftSide, btn);
        }

        btn->setIcon(ToolbarPolish::audioIcon(muted));
        btn->setToolTip(muted ? QStringLiteral("Unmute tab") : QStringLiteral("Mute tab"));
    };

    QObject::connect(safePage, &QWebEnginePage::recentlyAudibleChanged,
                     safeView, [syncTabIndicator](bool) { syncTabIndicator(); });
    QObject::connect(safePage, &QWebEnginePage::audioMutedChanged,
                     safeView, [syncTabIndicator](bool) { syncTabIndicator(); });

    syncTabIndicator();
}

} // namespace TabAudioController
