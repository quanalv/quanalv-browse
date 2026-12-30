#pragma once

#include <QIcon>
#include <QReadWriteLock>
#include <QSet>
#include <QString>
#include <QWebEngineUrlRequestInterceptor>
#include <atomic>

class QToolButton;
class QWidget;

// Thread-safe portable Ad & Tracker Blocker backed by QWebEngineUrlRequestInterceptor
// and a local filter list stored in QStandardPaths::AppLocalDataLocation.
class AdBlocker : public QWebEngineUrlRequestInterceptor {
    Q_OBJECT

public:
    explicit AdBlocker(QObject *parent = nullptr);

    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

    bool isEnabled() const { return m_enabled.load(std::memory_order_relaxed); }
    void setEnabled(bool enabled);
    qint64 blockedCount() const { return m_blockedCount.load(std::memory_order_relaxed); }

    void reloadCustomList();
    QString customListPath() const;
    QToolButton *createToolbarButton(QWidget *parent = nullptr);

signals:
    void blockedCountChanged(qint64 count);
    void enabledChanged(bool enabled);

private:
    bool shouldBlockHost(const QString &host) const;
    void loadDefaultDomains();
    void ensureCustomListFile() const;
    static QIcon shieldIcon(bool enabled);

    std::atomic<bool> m_enabled{true};
    std::atomic<qint64> m_blockedCount{0};
    mutable QReadWriteLock m_lock;
    QSet<QString> m_blockedDomains;
};
