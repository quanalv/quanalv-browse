#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

class DownloadManager;
class QLabel;
class QPushButton;
class QWidget;

// Provides the live bottom download bar and the full-width 0px square-corner
// qbrowse://downloads history page backed by SQLite (via DownloadManager).
class DownloadStore : public QObject {
    Q_OBJECT

public:
    using OpenPageFn = std::function<void()>;

    DownloadStore(DownloadManager *manager,
                  OpenPageFn openDownloadsPage,
                  QWidget *barParent = nullptr,
                  QObject *parent = nullptr);

    QWidget *barWidget() const { return m_bar; }
    QString renderFullPageHtml() const;

private:
    void syncBottomBar();
    static QString formatBytes(qint64 bytes);

    QPointer<DownloadManager> m_manager;
    OpenPageFn m_openDownloadsPage;
    QPointer<QWidget> m_bar;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_pauseBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;
    QPushButton *m_openFileBtn = nullptr;
    QPushButton *m_openFolderBtn = nullptr;
    qint64 m_lastShownId = 0;
    qint64 m_activeItemId = 0;
};
