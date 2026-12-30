#pragma once

#include <QObject>
#include <QUrl>
#include <functional>

class QWebEngineView;

// Replaces the default QWebEngineView right-click menu using
// QWebEngineContextMenuRequest (Open link in new tab, Copy link address,
// Save link/image, Copy/Paste, and Inspect element opening F12 DevTools).
namespace WebContextMenu {

using OpenTabFn = std::function<void(const QUrl &)>;
using OpenDevToolsFn = std::function<void()>;

void attach(QWebEngineView *view,
            OpenTabFn openInNewTab,
            OpenDevToolsFn openDevTools);

} // namespace WebContextMenu
