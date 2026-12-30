#pragma once

#include <QObject>
#include <QUrl>
#include <functional>

class QWebEngineProfile;
class QWidget;

// Configures Qt WebEngine's built-in Chromium PDF viewer (Qt 6.8+ portable API)
// and installs an optional Ctrl+O shortcut to open local PDF/web files directly
// in a new tab.
class PdfViewerConfig {
public:
    using OpenTabFn = std::function<void(const QUrl &)>;

    static void enable(QWebEngineProfile *profile);
    static bool isEnabled(const QWebEngineProfile *profile);
    static void openLocalFile(QWidget *parent, const OpenTabFn &openInNewTab);
    static void installOpenShortcut(QWidget *hostWindow, OpenTabFn openInNewTab);
};
