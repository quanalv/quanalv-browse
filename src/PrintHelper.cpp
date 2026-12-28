#include "PrintHelper.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QLabel>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <QWebEngineDownloadRequest>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <algorithm>

PrintHelper::PrintHelper(QWidget *host, ViewProvider viewProvider, QObject *parent)
    : QObject(parent),
      m_host(host),
      m_viewProvider(std::move(viewProvider)) {
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->installEventFilter(this);
    }
}

PrintHelper::~PrintHelper() {
    if (QCoreApplication *app = QCoreApplication::instance()) {
        app->removeEventFilter(this);
    }
}

void PrintHelper::attachPage(QWebEnginePage *page) {
    if (!page) {
        return;
    }

    QPointer<QWebEnginePage> safePage(page);
    connect(page, &QWebEnginePage::printRequested, this, [this, safePage]() {
        if (safePage) {
            exportPageToPdf(safePage);
        }
    });

    connect(page, &QWebEnginePage::pdfPrintingFinished,
            this, [this](const QString &filePath, bool success) {
        const QString name = QFileInfo(filePath).fileName();
        if (success) {
            showStatusToast(QStringLiteral("Saved PDF: %1").arg(name), false);
        } else {
            showStatusToast(QStringLiteral("Failed to save PDF: %1").arg(name), true);
        }
    });
}

void PrintHelper::exportCurrentToPdf() {
    if (!m_viewProvider) {
        return;
    }
    if (QWebEngineView *view = m_viewProvider()) {
        exportPageToPdf(view->page());
    }
}

void PrintHelper::saveCurrentAsHtml() {
    if (!m_viewProvider) {
        return;
    }
    if (QWebEngineView *view = m_viewProvider()) {
        savePageAsHtml(view->page());
    }
}

QString PrintHelper::sanitizeFileName(const QString &rawTitle) {
    QString cleaned = rawTitle.trimmed();
    cleaned.replace(QRegularExpression(QStringLiteral(R"([<>:"/\\|?*\x00-\x1F])")),
                    QStringLiteral("_"));
    cleaned.replace(QRegularExpression(QStringLiteral(R"(\s+)")), QStringLiteral(" "));
    cleaned = cleaned.trimmed();
    while (cleaned.endsWith(QLatin1Char('.'))) {
        cleaned.chop(1);
    }
    if (cleaned.size() > 64) {
        cleaned = cleaned.left(64).trimmed();
    }
    return cleaned.isEmpty() ? QStringLiteral("page") : cleaned;
}

QString PrintHelper::defaultSaveDirectory() {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    }
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    if (!dir.isEmpty()) {
        QDir().mkpath(dir);
    }
    return dir;
}

void PrintHelper::exportPageToPdf(QWebEnginePage *page) {
    if (!page) {
        return;
    }
    const QString suggested = QDir(defaultSaveDirectory()).filePath(
        sanitizeFileName(page->title()) + QStringLiteral(".pdf")
    );
    QString filePath = QFileDialog::getSaveFileName(
        m_host,
        QStringLiteral("Export Page to PDF"),
        suggested,
        QStringLiteral("PDF Files (*.pdf)")
    );
    if (filePath.isEmpty()) {
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".pdf");
    }
    page->printToPdf(filePath);
}

void PrintHelper::savePageAsHtml(QWebEnginePage *page) {
    if (!page) {
        return;
    }
    const QString suggested = QDir(defaultSaveDirectory()).filePath(
        sanitizeFileName(page->title()) + QStringLiteral(".html")
    );
    QString filePath = QFileDialog::getSaveFileName(
        m_host,
        QStringLiteral("Save Page As"),
        suggested,
        QStringLiteral("Webpage, Complete (*.html *.htm)")
    );
    if (filePath.isEmpty()) {
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".html"), Qt::CaseInsensitive) &&
        !filePath.endsWith(QStringLiteral(".htm"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".html");
    }
    page->save(filePath, QWebEngineDownloadRequest::CompleteHtmlSaveFormat);
    showStatusToast(QStringLiteral("Saved HTML: %1").arg(QFileInfo(filePath).fileName()), false);
}

void PrintHelper::showStatusToast(const QString &message, bool isError) {
    if (!m_host) {
        return;
    }
    if (!m_toast) {
        m_toast = new QLabel(
            m_host,
            Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus
        );
        m_toast->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_toast->setAttribute(Qt::WA_ShowWithoutActivating);
        m_toast->setAlignment(Qt::AlignCenter);
    }
    if (!m_toastTimer) {
        m_toastTimer = new QTimer(this);
        m_toastTimer->setSingleShot(true);
        connect(m_toastTimer, &QTimer::timeout, this, [this]() {
            if (m_toast) {
                m_toast->hide();
            }
        });
    }

    const QString borderColor = isError ? QStringLiteral("#B91C1C") : QStringLiteral("#102542");
    const QString textColor = isError ? QStringLiteral("#991B1B") : QStringLiteral("#0B192C");
    m_toast->setStyleSheet(QStringLiteral(
        "QLabel { background: #FFFFFF; color: %1; border: 1px solid %2; "
        "border-left: 4px solid %2; border-radius: 0px; padding: 8px 14px; "
        "font-size: 13px; font-weight: 600; }"
    ).arg(textColor, borderColor));

    m_toast->setText(message);
    m_toast->adjustSize();

    const int margin = 16;
    const int topOffset = 112;
    const QPoint localPos(
        std::max(margin, m_host->width() - m_toast->width() - margin),
        topOffset
    );
    m_toast->move(m_host->mapToGlobal(localPos));
    m_toast->show();
    m_toast->raise();
    m_toastTimer->start(2600);
}

bool PrintHelper::eventFilter(QObject *watched, QEvent *event) {
    if (!m_host || !m_host->isActiveWindow()) {
        return QObject::eventFilter(watched, event);
    }
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) {
        return QObject::eventFilter(watched, event);
    }

    auto *keyEvent = static_cast<QKeyEvent *>(event);
    const Qt::KeyboardModifiers mods = keyEvent->modifiers();
    if (!mods.testFlag(Qt::ControlModifier) ||
        mods.testFlag(Qt::ShiftModifier) ||
        mods.testFlag(Qt::AltModifier)) {
        return QObject::eventFilter(watched, event);
    }

    const int key = keyEvent->key();
    if (key != Qt::Key_P && key != Qt::Key_S) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }

    if (key == Qt::Key_P) {
        exportCurrentToPdf();
        return true;
    }
    if (key == Qt::Key_S) {
        saveCurrentAsHtml();
        return true;
    }

    return QObject::eventFilter(watched, event);
}
