#pragma once

#include <QObject>
#include <QUrl>
#include <functional>

class QWebEngineView;
class QWidget;

class ViewSourceHelper {
public:
    using CurrentViewFn = std::function<QWebEngineView *()>;
    using OpenTabFn = std::function<void(const QUrl &)>;

    // Builds the view-source:<url> target for a given page URL, or returns an
    // empty QUrl if the page is already a view-source tab or invalid.
    static QUrl viewSourceUrl(const QUrl &pageUrl);

    // Opens the active view's HTML source in a new tab via view-source:.
    static void openPageSource(QWebEngineView *view, const OpenTabFn &openInNewTab);

    // Installs an application-level Ctrl+U shortcut scoped to hostWindow so it
    // works reliably even while QWebEngineView holds keyboard focus.
    static void installShortcut(QWidget *hostWindow,
                                CurrentViewFn currentViewFn,
                                OpenTabFn openInNewTab);
};
