#include "PdfViewerConfig.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFileDialog>
#include <QKeyEvent>
#include <QPointer>
#include <QStandardPaths>
#include <QWebEngineProfile>
#include <QWebEngineSettings>
#include <QWidget>

namespace {

class OpenFileKeyFilter : public QObject {
public:
    OpenFileKeyFilter(QWidget *hostWindow, PdfViewerConfig::OpenTabFn openInNewTab)
        : QObject(hostWindow),
          m_host(hostWindow),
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
        if (mods == Qt::ControlModifier && ke->key() == Qt::Key_O) {
            PdfViewerConfig::openLocalFile(m_host, m_openInNewTab);
            return true;
        }
        return false;
    }

private:
    QPointer<QWidget> m_host;
    PdfViewerConfig::OpenTabFn m_openInNewTab;
};

} // namespace

void PdfViewerConfig::enable(QWebEngineProfile *profile) {
    if (!profile) {
        return;
    }
    if (QWebEngineSettings *settings = profile->settings()) {
        settings->setAttribute(QWebEngineSettings::PluginsEnabled, true);
        settings->setAttribute(QWebEngineSettings::PdfViewerEnabled, true);
    }
}

bool PdfViewerConfig::isEnabled(const QWebEngineProfile *profile) {
    if (!profile) {
        return false;
    }
    const QWebEngineSettings *settings = profile->settings();
    if (!settings) {
        return false;
    }
    return settings->testAttribute(QWebEngineSettings::PluginsEnabled) &&
           settings->testAttribute(QWebEngineSettings::PdfViewerEnabled);
}

void PdfViewerConfig::openLocalFile(QWidget *parent, const OpenTabFn &openInNewTab) {
    if (!openInNewTab) {
        return;
    }
    const QString startDir =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        parent,
        "Open File",
        startDir,
        "PDF & Web Files (*.pdf *.html *.htm);;PDF Documents (*.pdf);;All Files (*)"
    );
    if (!path.isEmpty()) {
        openInNewTab(QUrl::fromLocalFile(path));
    }
}

void PdfViewerConfig::installOpenShortcut(QWidget *hostWindow, OpenTabFn openInNewTab) {
    if (!hostWindow) {
        return;
    }
    auto *filter = new OpenFileKeyFilter(hostWindow, std::move(openInNewTab));
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(filter);
    }
}
