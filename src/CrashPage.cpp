#include "CrashPage.h"
#include "TabWebPage.h"

#include <QPointer>
#include <QTimer>
#include <QWebEngineView>
#include <memory>

namespace CrashPage {

QString statusLabel(QWebEnginePage::RenderProcessTerminationStatus status) {
    switch (status) {
    case QWebEnginePage::AbnormalTerminationStatus:
        return QStringLiteral("Abnormal termination");
    case QWebEnginePage::CrashedTerminationStatus:
        return QStringLiteral("Process crashed");
    case QWebEnginePage::KilledTerminationStatus:
        return QStringLiteral("Process killed");
    case QWebEnginePage::NormalTerminationStatus:
        return QStringLiteral("Normal termination");
    }
    return QStringLiteral("Unexpected termination");
}

QString renderHtml(const QUrl &failedUrl,
                   QWebEnginePage::RenderProcessTerminationStatus status,
                   int exitCode) {
    const QString urlText = failedUrl.isValid() && !failedUrl.isEmpty()
        ? failedUrl.toString().toHtmlEscaped()
        : QStringLiteral("(unknown URL)");
    const QString statusText = statusLabel(status).toHtmlEscaped();

    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>Tab Crashed</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F8FAFC; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; }"
        ".wrap { min-height: 100vh; display: flex; align-items: center; "
        "  justify-content: center; padding: 32px 20px; }"
        ".card { width: 100%; max-width: 600px; background: #FFFFFF; "
        "  border: 1px solid #CBD5E1; border-top: 3px solid #102542; padding: 28px 30px; }"
        ".eyebrow { font-size: 11px; font-weight: 700; text-transform: uppercase; "
        "  letter-spacing: 0.08em; color: #B91C1C; margin-bottom: 8px; }"
        "h1 { margin: 0 0 10px 0; font-size: 22px; font-weight: 700; color: #0B192C; }"
        ".lead { margin: 0 0 20px 0; font-size: 14px; line-height: 1.5; color: #475569; }"
        ".details { background: #F8FAFC; border: 1px solid #E2E8F0; padding: 14px 16px; "
        "  margin-bottom: 22px; font-size: 13px; }"
        ".row { display: flex; gap: 12px; padding: 4px 0; }"
        ".label { width: 105px; flex-shrink: 0; font-weight: 600; color: #334155; }"
        ".val { flex: 1; min-width: 0; color: #0F172A; word-break: break-all; "
        "  font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 12.5px; }"
        ".actions { display: flex; gap: 10px; }"
        ".btn { display: inline-block; padding: 9px 18px; background: #102542; "
        "  color: #FFFFFF; border: 1px solid #0B192C; text-decoration: none; "
        "  font-size: 13px; font-weight: 600; cursor: pointer; }"
        ".btn:hover { background: #1E3A5F; }"
        "</style></head><body>"
        "<div class='wrap'>"
        "  <main class='card'>"
        "    <div class='eyebrow'>Crash Recovery</div>"
        "    <h1>This tab ran into a problem</h1>"
        "    <p class='lead'>The renderer process for this page stopped unexpectedly. "
        "    You can reload the tab to try again.</p>"
        "    <div class='details'>"
        "      <div class='row'><span class='label'>Failed URL</span><span class='val'>%1</span></div>"
        "      <div class='row'><span class='label'>Status</span><span class='val'>%2</span></div>"
        "      <div class='row'><span class='label'>Exit code</span><span class='val'>%3</span></div>"
        "    </div>"
        "    <div class='actions'>"
        "      <a class='btn' href='qbrowse://crash/reload'>Reload Tab</a>"
        "    </div>"
        "  </main>"
        "</div>"
        "</body></html>"
    ).arg(urlText, statusText).arg(exitCode);
}

void attach(QWebEngineView *view, TabWebPage *page) {
    if (!view || !page) {
        return;
    }

    auto lastUrl = std::make_shared<QUrl>();
    QPointer<QWebEngineView> safeView(view);

    QObject::connect(view, &QWebEngineView::urlChanged, view, [lastUrl](const QUrl &url) {
        if (url.isValid() && !url.isEmpty() &&
            !(url.scheme() == QLatin1String("qbrowse") && url.host() == QLatin1String("crash"))) {
            *lastUrl = url;
        }
    });

    page->setNavigationInterceptor([safeView, lastUrl](const QUrl &url) -> bool {
        if (url.scheme() == QLatin1String("qbrowse") &&
            url.host() == QLatin1String("crash") &&
            url.path() == QLatin1String("/reload")) {
            const QUrl target = *lastUrl;
            QTimer::singleShot(0, safeView, [safeView, target]() {
                if (!safeView) {
                    return;
                }
                if (target.isValid() && !target.isEmpty()) {
                    safeView->setUrl(target);
                } else {
                    safeView->reload();
                }
            });
            return true; // Intercepted: do not navigate or invoke external protocol handler
        }
        return false;
    });

    QObject::connect(page, &QWebEnginePage::renderProcessTerminated, view,
                     [safeView, lastUrl](QWebEnginePage::RenderProcessTerminationStatus status,
                                         int exitCode) {
        if (status == QWebEnginePage::NormalTerminationStatus || !safeView) {
            return;
        }
        QUrl failedUrl = *lastUrl;
        if (!failedUrl.isValid() || failedUrl.isEmpty()) {
            failedUrl = safeView->url();
        }
        safeView->setHtml(renderHtml(failedUrl, status, exitCode),
                          QUrl(QStringLiteral("qbrowse://crash")));
    });
}

} // namespace CrashPage
