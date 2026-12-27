#include "DownloadStore.h"
#include "DownloadManager.h"

#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

DownloadStore::DownloadStore(DownloadManager *manager,
                             OpenPageFn openDownloadsPage,
                             QWidget *barParent,
                             QObject *parent)
    : QObject(parent),
      m_manager(manager),
      m_openDownloadsPage(std::move(openDownloadsPage)) {
    m_bar = new QWidget(barParent);
    m_bar->setObjectName(QStringLiteral("DownloadBottomBar"));
    m_bar->setStyleSheet(QStringLiteral(
        "QWidget#DownloadBottomBar { background: #F8FAFC; border-top: 1px solid #CBD5E1; }"
        "QLabel#dlFile { color: #0B192C; font-size: 13px; font-weight: 700; }"
        "QLabel#dlStatus { color: #475569; font-size: 12px; }"
        "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #CBD5E1; "
        "border-radius: 0px; padding: 4px 10px; font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: #E2E8F0; border-color: #102542; }"
        "QPushButton:disabled { color: #94A3B8; background: #F1F5F9; }"
    ));

    auto *layout = new QHBoxLayout(m_bar);
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setSpacing(8);

    m_fileLabel = new QLabel(m_bar);
    m_fileLabel->setObjectName(QStringLiteral("dlFile"));

    m_statusLabel = new QLabel(m_bar);
    m_statusLabel->setObjectName(QStringLiteral("dlStatus"));

    m_pauseBtn = new QPushButton(QStringLiteral("Pause"), m_bar);
    m_cancelBtn = new QPushButton(QStringLiteral("Cancel"), m_bar);
    m_cancelBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: #FFFFFF; color: #B91C1C; border: 1px solid #FCA5A5; "
        "border-radius: 0px; padding: 4px 10px; font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: #FEF2F2; border-color: #B91C1C; }"
    ));
    m_openFileBtn = new QPushButton(QStringLiteral("Open file"), m_bar);
    m_openFolderBtn = new QPushButton(QStringLiteral("Open folder"), m_bar);
    auto *showAllBtn = new QPushButton(QStringLiteral("All downloads"), m_bar);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), m_bar);
    closeBtn->setFixedWidth(28);
    closeBtn->setToolTip(QStringLiteral("Hide download bar"));

    layout->addWidget(m_fileLabel);
    layout->addWidget(m_statusLabel);
    layout->addStretch(1);
    layout->addWidget(m_pauseBtn);
    layout->addWidget(m_cancelBtn);
    layout->addWidget(m_openFileBtn);
    layout->addWidget(m_openFolderBtn);
    layout->addWidget(showAllBtn);
    layout->addWidget(closeBtn);

    connect(m_pauseBtn, &QPushButton::clicked, this, [this]() {
        if (m_manager && m_activeItemId > 0) {
            m_manager->togglePauseById(m_activeItemId);
        }
    });
    connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
        if (m_manager && m_activeItemId > 0) {
            m_manager->cancelById(m_activeItemId);
        }
    });

    connect(m_openFileBtn, &QPushButton::clicked, this, [this]() {
        if (m_manager && m_activeItemId > 0) {
            m_manager->openFileById(m_activeItemId);
        }
    });
    connect(m_openFolderBtn, &QPushButton::clicked, this, [this]() {
        if (m_manager && m_activeItemId > 0) {
            m_manager->openFolderById(m_activeItemId);
        }
    });
    connect(showAllBtn, &QPushButton::clicked, this, [this]() {
        if (m_openDownloadsPage) {
            m_openDownloadsPage();
        }
    });
    connect(closeBtn, &QPushButton::clicked, this, [this]() {
        if (m_bar) {
            m_bar->hide();
        }
    });

    m_bar->hide();

    if (m_manager) {
        const auto existing = m_manager->items();
        if (!existing.isEmpty()) {
            m_lastShownId = existing.first().id;
        }
        connect(m_manager, &DownloadManager::downloadsChanged,
                this, &DownloadStore::syncBottomBar);
    }
}

void DownloadStore::syncBottomBar() {
    if (!m_manager || !m_bar) {
        return;
    }
    const auto list = m_manager->items();
    if (list.isEmpty()) {
        m_activeItemId = 0;
        m_bar->hide();
        return;
    }

    const DownloadItem &latest = list.first();
    const bool isNewDownload = (latest.id != m_lastShownId);
    if (isNewDownload) {
        m_lastShownId = latest.id;
        m_bar->show();
    } else if (!m_bar->isVisible() && latest.status == QLatin1String("in_progress")) {
        m_bar->show();
    }

    m_activeItemId = latest.id;
    m_fileLabel->setText(latest.fileName.left(42));

    QString statusText;
    const bool inProgress = (latest.status == QLatin1String("in_progress"));
    if (inProgress) {
        const int pct = latest.totalBytes > 0
            ? static_cast<int>((latest.receivedBytes * 100) / latest.totalBytes)
            : 0;
        const QString prefix = latest.isPaused
            ? QStringLiteral("Paused")
            : QStringLiteral("Downloading");
        statusText = latest.totalBytes > 0
            ? QStringLiteral("%1 %2% (%3 / %4)")
                  .arg(prefix)
                  .arg(pct)
                  .arg(formatBytes(latest.receivedBytes), formatBytes(latest.totalBytes))
            : QStringLiteral("%1 %2").arg(prefix, formatBytes(latest.receivedBytes));
    } else if (latest.status == QLatin1String("completed")) {
        statusText = QStringLiteral("Completed · %1")
            .arg(formatBytes(latest.totalBytes > 0 ? latest.totalBytes : latest.receivedBytes));
    } else if (latest.status == QLatin1String("cancelled")) {
        statusText = QStringLiteral("Canceled");
    } else {
        statusText = QStringLiteral("Failed");
    }
    m_statusLabel->setText(statusText);

    m_pauseBtn->setVisible(inProgress);
    m_pauseBtn->setText(latest.isPaused ? QStringLiteral("Resume") : QStringLiteral("Pause"));
    m_cancelBtn->setVisible(inProgress);

    const bool canOpen =
        latest.status == QLatin1String("completed") && QFileInfo::exists(latest.savePath);
    m_openFileBtn->setVisible(!inProgress);
    m_openFileBtn->setEnabled(canOpen);
}

QString DownloadStore::formatBytes(qint64 bytes) {
    if (bytes < 0) {
        return QStringLiteral("0 B");
    }
    const double kb = 1024.0;
    const double mb = kb * 1024.0;
    const double gb = mb * 1024.0;
    if (bytes >= gb) {
        return QString::number(bytes / gb, 'f', 2) + QStringLiteral(" GB");
    }
    if (bytes >= mb) {
        return QString::number(bytes / mb, 'f', 1) + QStringLiteral(" MB");
    }
    if (bytes >= kb) {
        return QString::number(bytes / kb, 'f', 1) + QStringLiteral(" KB");
    }
    return QString::number(bytes) + QStringLiteral(" B");
}

QString DownloadStore::renderFullPageHtml() const {
    const auto items = m_manager ? m_manager->items() : QVector<DownloadItem>{};
    QString rows;
    if (items.isEmpty()) {
        rows = QStringLiteral(
            "<div class='empty'>No downloads yet. Files you download will appear here.</div>"
        );
    } else {
        for (const DownloadItem &item : items) {
            const QString safeName = item.fileName.toHtmlEscaped();
            const QString safeHost = item.url.host().isEmpty()
                ? item.url.toString().toHtmlEscaped()
                : item.url.host().toHtmlEscaped();
            const QString ext = QFileInfo(item.fileName).suffix().toUpper().left(4);
            const QString badge = ext.isEmpty() ? QStringLiteral("FILE") : ext.toHtmlEscaped();

            QString statusText;
            QString statusClass;
            if (item.status == QLatin1String("completed")) {
                statusText = QStringLiteral("Completed · ") +
                             formatBytes(item.totalBytes > 0 ? item.totalBytes : item.receivedBytes);
                statusClass = QStringLiteral("status-ok");
            } else if (item.status == QLatin1String("in_progress")) {
                const int pct = item.totalBytes > 0
                    ? static_cast<int>((item.receivedBytes * 100) / item.totalBytes)
                    : 0;
                const QString prefix = item.isPaused
                    ? QStringLiteral("Paused")
                    : QStringLiteral("Downloading");
                statusText = item.totalBytes > 0
                    ? QStringLiteral("%1 %2% (%3 / %4)")
                          .arg(prefix)
                          .arg(pct)
                          .arg(formatBytes(item.receivedBytes), formatBytes(item.totalBytes))
                    : QStringLiteral("%1 %2").arg(prefix, formatBytes(item.receivedBytes));
                statusClass = QStringLiteral("status-prog");
            } else if (item.status == QLatin1String("cancelled")) {
                statusText = QStringLiteral("Canceled");
                statusClass = QStringLiteral("status-err");
            } else {
                statusText = QStringLiteral("Failed");
                statusClass = QStringLiteral("status-err");
            }

            const bool exists = QFileInfo::exists(item.savePath);
            QString actions;
            if (item.status == QLatin1String("in_progress")) {
                const QString pauseLabel = item.isPaused
                    ? QStringLiteral("Resume")
                    : QStringLiteral("Pause");
                actions = QStringLiteral(
                    "<a class='action' href='qbrowse://downloads/pause?id=%1'>%2</a>"
                    "<a class='action action-danger' href='qbrowse://downloads/cancel?id=%1'>Cancel</a>"
                ).arg(item.id).arg(pauseLabel);
            } else if (item.status == QLatin1String("completed") && exists) {
                actions = QStringLiteral(
                    "<a class='action' href='qbrowse://downloads/open?id=%1'>Open file</a>"
                    "<a class='action' href='qbrowse://downloads/folder?id=%1'>Open folder</a>"
                ).arg(item.id);
            } else {
                actions = QStringLiteral(
                    "<a class='action' href='qbrowse://downloads/folder?id=%1'>Open folder</a>"
                ).arg(item.id);
            }

            rows += QStringLiteral(
                "<div class='row' data-search='%1 %2 %5'>"
                "  <span class='badge'>%3</span>"
                "  <div class='meta'>"
                "    <div class='title'>%1</div>"
                "    <div class='sub'><span class='%4'>%5</span> · %2</div>"
                "  </div>"
                "  <div class='actions'>%6</div>"
                "</div>"
            ).arg(safeName, safeHost, badge, statusClass, statusText.toHtmlEscaped(), actions);
        }
    }

    return QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>Downloads</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F5F7FB; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
        ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
        "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
        ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
        "  font-size: 18px; font-weight: 700; color: #0B192C; letter-spacing: -0.01em; }"
        ".search-wrap { flex: 1; padding: 0 24px; display: flex; align-items: center; }"
        "#filter { width: 100%; max-width: 680px; height: 36px; padding: 0 12px; "
        "  background: #F1F5F9; border: 1px solid #CBD5E1; color: #0F172A; "
        "  font-size: 13px; outline: none; }"
        "#filter:focus { background: #FFFFFF; border-color: #102542; }"
        ".body { display: flex; flex: 1; width: 100%; }"
        ".sidebar { width: 248px; flex-shrink: 0; background: #FFFFFF; "
        "  border-right: 1px solid #D8E0EA; padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: #1E293B; font-size: 13px; font-weight: 600; "
        "  border-left: 3px solid transparent; }"
        ".nav-item:hover { background: #F1F5F9; }"
        ".nav-item.active { background: #EBF3FE; color: #102542; border-left-color: #102542; }"
        ".nav-danger { color: #991B1B; }"
        ".nav-danger:hover { background: #FEF2F2; }"
        ".main { flex: 1; min-width: 0; width: 100%; background: #FFFFFF; }"
        ".list-head { display: flex; justify-content: space-between; align-items: center; "
        "  padding: 12px 24px; background: #F8FAFC; border-bottom: 1px solid #E2E8F0; "
        "  font-size: 12px; font-weight: 600; color: #475569; text-transform: uppercase; "
        "  letter-spacing: 0.04em; }"
        ".row { display: flex; align-items: center; gap: 14px; width: 100%; "
        "  padding: 12px 24px; border-bottom: 1px solid #EEF2F6; }"
        ".row:hover { background: #F1F5F9; }"
        ".badge { min-width: 40px; height: 26px; padding: 0 6px; "
        "  display: inline-flex; align-items: center; justify-content: center; "
        "  background: #E2E8F0; color: #0B192C; font-size: 10.5px; font-weight: 700; flex-shrink: 0; }"
        ".meta { flex: 1; min-width: 0; }"
        ".title { font-size: 14px; font-weight: 600; color: #0F172A; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".sub { font-size: 12px; color: #64748B; margin-top: 2px; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".status-ok { color: #15803D; font-weight: 600; }"
        ".status-prog { color: #1D4ED8; font-weight: 600; }"
        ".status-err { color: #B91C1C; font-weight: 600; }"
        ".actions { display: flex; gap: 8px; flex-shrink: 0; }"
        ".action { padding: 5px 12px; border: 1px solid #CBD5E1; "
        "  background: #FFFFFF; color: #0B192C; text-decoration: none; font-size: 12px; font-weight: 600; }"
        ".action:hover { background: #E2E8F0; border-color: #102542; }"
        ".action-danger { color: #B91C1C; border-color: #FCA5A5; }"
        ".action-danger:hover { background: #FEF2F2; border-color: #B91C1C; }"
        ".empty { padding: 48px 24px; color: #64748B; font-size: 14px; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'>"
        "    <div class='brand'>Downloads</div>"
        "    <div class='search-wrap'>"
        "      <input id='filter' type='search' placeholder='Search downloads'>"
        "    </div>"
        "  </header>"
        "  <div class='body'>"
        "    <aside class='sidebar'>"
        "      <nav>"
        "        <a class='nav-item active' href='#all'>All downloads</a>"
        "        <a class='nav-item' href='qbrowse://downloads/open-folder'>Open downloads folder</a>"
        "        <a class='nav-item nav-danger' href='qbrowse://downloads/clear'>Clear list</a>"
        "      </nav>"
        "    </aside>"
        "    <main class='main'>"
        "      <div class='list-head'><span>Downloaded files</span><span id='count'>%1 item(s)</span></div>"
        "      <div id='rows'>%2</div>"
        "    </main>"
        "  </div>"
        "</div>"
        "<script>"
        "const input = document.getElementById('filter');"
        "const rows = Array.from(document.querySelectorAll('#rows .row'));"
        "const count = document.getElementById('count');"
        "if (input) {"
        "  input.addEventListener('input', () => {"
        "    const q = input.value.trim().toLowerCase();"
        "    let shown = 0;"
        "    for (const r of rows) {"
        "      const match = !q || (r.dataset.search || '').toLowerCase().includes(q);"
        "      r.style.display = match ? 'flex' : 'none';"
        "      if (match) shown++;"
        "    }"
        "    count.textContent = shown + ' item(s)';"
        "  });"
        "}"
        "</script></body></html>"
    ).arg(items.size()).arg(rows);
}
