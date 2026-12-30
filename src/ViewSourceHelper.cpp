#include "ViewSourceHelper.h"

#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QPointer>
#include <QWebEngineView>
#include <QWidget>

namespace {

class ViewSourceKeyFilter : public QObject {
public:
    ViewSourceKeyFilter(QWidget *hostWindow,
                        ViewSourceHelper::CurrentViewFn currentViewFn,
                        ViewSourceHelper::OpenTabFn openInNewTab)
        : QObject(hostWindow),
          m_host(hostWindow),
          m_currentView(std::move(currentViewFn)),
          m_openInNewTab(std::move(openInNewTab)) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        Q_UNUSED(watched);
        if (event->type() != QEvent::KeyPress || !m_host || !m_host->isActiveWindow()) {
            return false;
        }
        auto *ke = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers mods =
            ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier);
        if (mods == Qt::ControlModifier && ke->key() == Qt::Key_U) {
            if (m_currentView) {
                ViewSourceHelper::openPageSource(m_currentView(), m_openInNewTab);
            }
            return true;
        }
        return false;
    }

private:
    QPointer<QWidget> m_host;
    ViewSourceHelper::CurrentViewFn m_currentView;
    ViewSourceHelper::OpenTabFn m_openInNewTab;
};

} // namespace

QUrl ViewSourceHelper::viewSourceUrl(const QUrl &pageUrl) {
    if (!pageUrl.isValid() || pageUrl.isEmpty()) {
        return QUrl();
    }
    if (pageUrl.scheme().compare(QStringLiteral("view-source"), Qt::CaseInsensitive) == 0) {
        return QUrl();
    }
    return QUrl(QStringLiteral("view-source:") + pageUrl.toString());
}

void ViewSourceHelper::openPageSource(QWebEngineView *view, const OpenTabFn &openInNewTab) {
    if (!view || !openInNewTab) {
        return;
    }
    const QUrl target = viewSourceUrl(view->url());
    if (target.isValid() && !target.isEmpty()) {
        openInNewTab(target);
    }
}

void ViewSourceHelper::installShortcut(QWidget *hostWindow,
                                       CurrentViewFn currentViewFn,
                                       OpenTabFn openInNewTab) {
    if (!hostWindow) {
        return;
    }
    auto *filter = new ViewSourceKeyFilter(
        hostWindow, std::move(currentViewFn), std::move(openInNewTab));
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(filter);
    }
}
