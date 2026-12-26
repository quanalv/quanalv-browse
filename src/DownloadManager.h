#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QUrl>
#include <QVector>

class QWebEngineDownloadRequest;

struct DownloadItem {
    qint64 id = 0;
    QString fileName;
    QUrl url;
    QString savePath;
    qint64 receivedBytes = 0;
    qint64 totalBytes = 0;
    QString status; // "in_progress", "completed", "cancelled", "interrupted"
};

// Portable SQLite-backed download manager and qbrowse://downloads HTML renderer.
class DownloadManager : public QObject {
    Q_OBJECT

public:
    explicit DownloadManager(QObject *parent = nullptr);
    ~DownloadManager() override;

    void handleDownload(QWebEngineDownloadRequest *download);
    QVector<DownloadItem> items() const;
    void clearCompleted();
    void openFileById(qint64 id) const;
    void openFolderById(qint64 id) const;
    void openDownloadsFolder() const;
    QString downloadsDirectory() const;
    QString renderPageHtml() const;

signals:
    void downloadsChanged();

private:
    QString uniqueFileName(const QString &dirPath, const QString &desiredName) const;
    void updateRecord(const DownloadItem &item);
    static QString formatBytes(qint64 bytes);

    QSqlDatabase m_db;
    QString m_connectionName;
    QVector<DownloadItem> m_items;
};
