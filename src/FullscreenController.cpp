#include "FullscreenController.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QWebEngineFullScreenRequest>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <QWidget>

FullscreenController::FullscreenController(QWidget *window,
                                           QWebEngineProfile *profile,
                                           QVector<QWidget *> chromeWidgets,
                                           QObject *parent)
    : QObject(parent), m_window(window) {
    if (profile && profile->settings()) {
        profile->settings()->setAttribute(
            QWebEngineSettings::FullScreenSupportEnabled, true);
    }

    for (QWidget *w : chromeWidgets) {
        if (w) {
            m_chrome.push_back({w, w->isVisible()});
        }
    }

    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(this);
    }
}

FullscreenController::~FullscreenController() {
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->removeEventFilter(this);
    }
}

void FullscreenController::attachView(QWebEngineView *view) {
    if (!view || !view->page()) {
        return;
    }

    if (view->settings()) {
        view->settings()->setAttribute(
            QWebEngineSettings::FullScreenSupportEnabled, true);
    }

    connect(view->page(), &QWebEnginePage::fullScreenRequested,
            this, [this, view](QWebEngineFullScreenRequest request) {
        request.accept();
        if (request.toggleOn()) {
            enterFullscreen(view);
        } else {
            exitFullscreen();
        }
    });

    connect(view, &QObject::destroyed, this, [this, view]() {
        if (m_isFullscreen && m_fullscreenView == view) {
            exitFullscreen();
        }
    });
}

void FullscreenController::enterFullscreen(QWebEngineView *view) {
    if (!m_window) {
        return;
    }
    m_fullscreenView = view;
    if (m_isFullscreen) {
        return;
    }

    m_wasMaximized = m_window->isMaximized();
    for (ChromeEntry &entry : m_chrome) {
        if (entry.widget) {
            entry.wasVisible = entry.widget->isVisible();
            entry.widget->hide();
        }
    }

    m_isFullscreen = true;
    m_window->showFullScreen();
}

void FullscreenController::exitFullscreen() {
    if (!m_isFullscreen) {
        return;
    }

    m_isFullscreen = false;
    m_fullscreenView = nullptr;
    restoreChrome();

    if (m_window) {
        if (m_wasMaximized) {
            m_window->showMaximized();
        } else {
            m_window->showNormal();
        }
    }
}

void FullscreenController::restoreChrome() {
    for (const ChromeEntry &entry : m_chrome) {
        if (entry.widget && entry.wasVisible) {
            entry.widget->show();
        }
    }
}

bool FullscreenController::eventFilter(QObject *watched, QEvent *event) {
    if (!m_isFullscreen || !m_window || !m_window->isActiveWindow()) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) {
        return QObject::eventFilter(watched, event);
    }

    auto *keyEvent = static_cast<QKeyEvent *>(event);
    if (keyEvent->key() != Qt::Key_Escape) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }

    if (m_fullscreenView) {
        m_fullscreenView->triggerPageAction(QWebEnginePage::ExitFullScreen);
    }
    exitFullscreen();
    return true;
}
