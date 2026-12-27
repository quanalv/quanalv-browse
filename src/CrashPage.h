#pragma once

#include <QString>
#include <QUrl>
#include <QWebEnginePage>

class QWebEngineView;
class TabWebPage;

// Handles QWebEnginePage::renderProcessTerminated by rendering a Light Mode
// 0px square-corner recovery page and intercepting qbrowse://crash/reload.
namespace CrashPage {

void attach(QWebEngineView *view, TabWebPage *page);

QString statusLabel(QWebEnginePage::RenderProcessTerminationStatus status);

QString renderHtml(const QUrl &failedUrl,
                   QWebEnginePage::RenderProcessTerminationStatus status,
                   int exitCode);

} // namespace CrashPage
