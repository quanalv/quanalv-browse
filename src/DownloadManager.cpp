#include "DownloadManager.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>
#include <QWebEngineDownloadRequest>

DownloadManager::DownloadManager(QObject *parent)
    : QObject(parent),
      m_connectionName("quanalv_downloads_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dataDir + "/downloads.db");

    if (m_db.open()) {
        QSqlQuery query(m_db);
        query.exec(
            "CREATE TABLE IF NOT EXISTS downloads ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  file_name TEXT NOT NULL,"
            "  url TEXT NOT NULL,"
            "  save_path TEXT NOT NULL,"
            "  total_bytes INTEGER NOT NULL DEFAULT 0,"
            "  status TEXT NOT NULL DEFAULT 'completed',"
            "  created_at INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
            ")"
        );

        QSqlQuery loadQuery(m_db);
        if (loadQuery.exec(
                "SELECT id, file_name, url, save_path, total_bytes, status "
                "FROM downloads ORDER BY id DESC LIMIT 200")) {
            while (loadQuery.next()) {
                DownloadItem item;
                item.id = loadQuery.value(0).toLongLong();
                item.fileName = loadQuery.value(1).toString();
                item.url = QUrl(loadQuery.value(2).toString());
                item.savePath = loadQuery.value(3).toString();
                item.totalBytes = loadQuery.value(4).toLongLong();
                item.receivedBytes = item.totalBytes;
                item.status = loadQuery.value(5).toString();
                if (item.status == QLatin1String("in_progress")) {
                    item.status = QStringLiteral("interrupted");
                }
                m_items.push_back(item);
            }
        }
    }
}

DownloadManager::~DownloadManager() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString DownloadManager::downloadsDirectory() const {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
              QStringLiteral("/downloads");
    }
    QDir().mkpath(dir);
    return dir;
}

QString DownloadManager::uniqueFileName(const QString &dirPath, const QString &desiredName) const {
    const QString fallback = desiredName.trimmed().isEmpty()
        ? QStringLiteral("download")
        : QFileInfo(desiredName).fileName();
    QDir dir(dirPath);
    if (!dir.exists(fallback)) {
        return fallback;
    }

    const QFileInfo info(fallback);
    const QString base = info.completeBaseName();
    const QString ext = info.suffix();
    for (int i = 1; i < 10000; ++i) {
        const QString candidate = ext.isEmpty()
            ? QStringLiteral("%1 (%2)").arg(base).arg(i)
            : QStringLiteral("%1 (%2).%3").arg(base).arg(i).arg(ext);
        if (!dir.exists(candidate)) {
            return candidate;
        }
    }
    return fallback;
}

void DownloadManager::handleDownload(QWebEngineDownloadRequest *download) {
    if (!download) {
        return;
    }

    const QString dirPath = downloadsDirectory();
    const QString fileName = uniqueFileName(dirPath, download->downloadFileName());
    const QString fullPath = QDir(dirPath).filePath(fileName);

    download->setDownloadDirectory(dirPath);
    download->setDownloadFileName(fileName);

    DownloadItem entry;
    entry.fileName = fileName;
    entry.url = download->url();
    entry.savePath = fullPath;
    entry.receivedBytes = download->receivedBytes();
    entry.totalBytes = download->totalBytes();
    entry.status = QStringLiteral("in_progress");

    if (m_db.isOpen()) {
        QSqlQuery query(m_db);
        query.prepare(
            "INSERT INTO downloads (file_name, url, save_path, total_bytes, status) "
            "VALUES (?, ?, ?, ?, ?)"
        );
        query.addBindValue(entry.fileName);
        query.addBindValue(entry.url.toString());
        query.addBindValue(entry.savePath);
        query.addBindValue(entry.totalBytes);
        query.addBindValue(entry.status);
        if (query.exec()) {
            entry.id = query.lastInsertId().toLongLong();
        }
    }
    if (entry.id == 0) {
        entry.id = m_items.isEmpty() ? 1 : (m_items.first().id + 1);
    }

    m_items.prepend(entry);
    const qint64 entryId = entry.id;
    m_activeRequests.insert(entryId, download);

    auto syncProgress = [this, download, entryId]() {
        for (DownloadItem &item : m_items) {
            if (item.id == entryId) {
                item.receivedBytes = download->receivedBytes();
                item.totalBytes = download->totalBytes();
                item.isPaused = download->isPaused();
                break;
            }
        }
        emit downloadsChanged();
    };

    connect(download, &QWebEngineDownloadRequest::receivedBytesChanged, this, syncProgress);
    connect(download, &QWebEngineDownloadRequest::totalBytesChanged, this, syncProgress);
    connect(download, &QWebEngineDownloadRequest::isPausedChanged, this, syncProgress);
    connect(download, &QWebEngineDownloadRequest::stateChanged,
            this, [this, download, entryId](QWebEngineDownloadRequest::DownloadState state) {
        for (DownloadItem &item : m_items) {
            if (item.id == entryId) {
                item.receivedBytes = download->receivedBytes();
                item.totalBytes = download->totalBytes();
                item.isPaused = download->isPaused();
                switch (state) {
                case QWebEngineDownloadRequest::DownloadCompleted:
                    item.status = QStringLiteral("completed");
                    item.isPaused = false;
                    m_activeRequests.remove(entryId);
                    break;
                case QWebEngineDownloadRequest::DownloadCancelled:
                    item.status = QStringLiteral("cancelled");
                    item.isPaused = false;
                    m_activeRequests.remove(entryId);
                    break;
                case QWebEngineDownloadRequest::DownloadInterrupted:
                    item.status = QStringLiteral("interrupted");
                    item.isPaused = false;
                    m_activeRequests.remove(entryId);
                    break;
                default:
                    item.status = QStringLiteral("in_progress");
                    break;
                }
                updateRecord(item);
                break;
            }
        }
        emit downloadsChanged();
    });

    download->accept();
    emit downloadsChanged();
}

void DownloadManager::updateRecord(const DownloadItem &item) {
    if (!m_db.isOpen() || item.id <= 0) {
        return;
    }
    QSqlQuery query(m_db);
    query.prepare("UPDATE downloads SET total_bytes = ?, status = ? WHERE id = ?");
    query.addBindValue(item.totalBytes > 0 ? item.totalBytes : item.receivedBytes);
    query.addBindValue(item.status);
    query.addBindValue(item.id);
    query.exec();
}

QVector<DownloadItem> DownloadManager::items() const {
    return m_items;
}

void DownloadManager::clearCompleted() {
    QVector<DownloadItem> active;
    for (const DownloadItem &item : m_items) {
        if (item.status == QLatin1String("in_progress")) {
            active.push_back(item);
        }
    }
    m_items = active;

    if (m_db.isOpen()) {
        QSqlQuery query(m_db);
        query.exec("DELETE FROM downloads WHERE status != 'in_progress'");
    }
    emit downloadsChanged();
}

void DownloadManager::togglePauseById(qint64 id) {
    auto it = m_activeRequests.find(id);
    if (it == m_activeRequests.end() || !it.value()) {
        return;
    }
    QWebEngineDownloadRequest *req = it.value();
    if (req->isPaused()) {
        req->resume();
    } else {
        req->pause();
    }
    for (DownloadItem &item : m_items) {
        if (item.id == id) {
            item.isPaused = req->isPaused();
            break;
        }
    }
    emit downloadsChanged();
}

void DownloadManager::cancelById(qint64 id) {
    auto it = m_activeRequests.find(id);
    if (it == m_activeRequests.end() || !it.value()) {
        return;
    }
    it.value()->cancel();
}

void DownloadManager::openFileById(qint64 id) const {
    for (const DownloadItem &item : m_items) {
        if (item.id == id && QFileInfo::exists(item.savePath)) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(item.savePath));
            return;
        }
    }
}

void DownloadManager::openFolderById(qint64 id) const {
    for (const DownloadItem &item : m_items) {
        if (item.id == id) {
            const QString folder = QFileInfo(item.savePath).absolutePath();
            if (QDir(folder).exists()) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
                return;
            }
        }
    }
    openDownloadsFolder();
}

void DownloadManager::openDownloadsFolder() const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(downloadsDirectory()));
}

QString DownloadManager::formatBytes(qint64 bytes) {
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

QString DownloadManager::renderPageHtml() const {
    QString rows;
    if (m_items.isEmpty()) {
        rows = QStringLiteral(
            "<div class='empty'>No downloads yet. Files you download will appear here.</div>"
        );
    } else {
        for (const DownloadItem &item : m_items) {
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
                statusText = item.totalBytes > 0
                    ? QStringLiteral("Downloading %1% (%2 / %3)")
                          .arg(pct)
                          .arg(formatBytes(item.receivedBytes), formatBytes(item.totalBytes))
                    : QStringLiteral("Downloading %1").arg(formatBytes(item.receivedBytes));
                statusClass = QStringLiteral("status-prog");
            } else if (item.status == QLatin1String("cancelled")) {
                statusText = QStringLiteral("Cancelled");
                statusClass = QStringLiteral("status-err");
            } else {
                statusText = QStringLiteral("Interrupted");
                statusClass = QStringLiteral("status-err");
            }

            const bool exists = QFileInfo::exists(item.savePath);
            QString actions;
            if (item.status == QLatin1String("completed") && exists) {
                actions = QStringLiteral(
                    "<a class='action' href='qbrowse://downloads/open?id=%1'>Open</a>"
                    "<a class='action' href='qbrowse://downloads/folder?id=%1'>Show in folder</a>"
                ).arg(item.id);
            } else {
                actions = QStringLiteral(
                    "<a class='action' href='qbrowse://downloads/folder?id=%1'>Folder</a>"
                ).arg(item.id);
            }

            rows += QStringLiteral(
                "<div class='row' data-search='%1 %2'>"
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
        "* { box-sizing: border-box; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F8F9FA; color: #1F2937; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
        ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
        "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #E5E7EB; }"
        ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
        "  font-size: 18px; font-weight: 700; color: #1F2937; letter-spacing: -0.01em; }"
        ".search-wrap { flex: 1; padding: 0 24px; display: flex; align-items: center; }"
        "#filter { width: 100%; max-width: 680px; height: 36px; padding: 0 12px; "
        "  background: #F8F9FA; border: 1px solid #E5E7EB; border-radius: 8px; color: #1F2937; "
        "  font-size: 13px; outline: none; }"
        "#filter:focus { background: #FFFFFF; border-color: #2563EB; }"
        ".body { display: flex; flex: 1; width: 100%; }"
        ".sidebar { width: 248px; flex-shrink: 0; background: #FFFFFF; "
        "  border-right: 1px solid #E5E7EB; padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: #374151; font-size: 13px; font-weight: 600; "
        "  border-left: 3px solid transparent; }"
        ".nav-item:hover { background: #F3F4F6; }"
        ".nav-item.active { background: #EFF6FF; color: #2563EB; border-left-color: #2563EB; }"
        ".nav-danger { color: #B91C1C; }"
        ".nav-danger:hover { background: #FEF2F2; }"
        ".main { flex: 1; min-width: 0; background: #FFFFFF; }"
        ".list-head { display: flex; justify-content: space-between; align-items: center; "
        "  padding: 12px 24px; background: #F8F9FA; border-bottom: 1px solid #E5E7EB; "
        "  font-size: 12px; font-weight: 600; color: #6B7280; text-transform: uppercase; "
        "  letter-spacing: 0.04em; }"
        ".row { display: flex; align-items: center; gap: 14px; padding: 14px 24px; "
        "  border-bottom: 1px solid #F3F4F6; }"
        ".row:hover { background: #F9FAFB; }"
        ".badge { min-width: 40px; height: 32px; padding: 0 6px; border-radius: 8px; "
        "  display: inline-flex; align-items: center; justify-content: center; "
        "  background: #EFF6FF; color: #2563EB; font-size: 10.5px; font-weight: 700; flex-shrink: 0; }"
        ".meta { flex: 1; min-width: 0; }"
        ".title { font-size: 14px; font-weight: 600; color: #1F2937; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".sub { font-size: 12px; color: #6B7280; margin-top: 2px; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".status-ok { color: #059669; font-weight: 600; }"
        ".status-prog { color: #2563EB; font-weight: 600; }"
        ".status-err { color: #DC2626; font-weight: 600; }"
        ".actions { display: flex; gap: 8px; flex-shrink: 0; }"
        ".action { padding: 6px 12px; border: 1px solid #E5E7EB; border-radius: 7px; "
        "  background: #FFFFFF; color: #1F2937; text-decoration: none; font-size: 12px; font-weight: 600; }"
        ".action:hover { background: #F3F4F6; border-color: #D1D5DB; }"
        ".empty { padding: 48px 24px; color: #6B7280; font-size: 14px; }"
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
        "        <a class='nav-item nav-danger' href='qbrowse://downloads/clear'>Clear download list</a>"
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
    ).arg(m_items.size()).arg(rows);
}
