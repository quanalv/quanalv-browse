#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QUrl>
#include <QVector>
#include <QWebEnginePermission>

class QWebEnginePage;
class QWidget;

struct PermissionEntry {
    QString origin;
    QString feature;
    bool granted = false;
};

class PermissionStore : public QObject {
    Q_OBJECT

public:
    explicit PermissionStore(QObject *parent = nullptr);
    ~PermissionStore() override;

    static QString normalizeOrigin(const QUrl &origin);
    static QString featureKey(QWebEnginePermission::PermissionType type);
    static QString featureLabel(QWebEnginePermission::PermissionType type);
    static void showSitePermissionsDialog(QWidget *parent,
                                          QWebEnginePage *page,
                                          PermissionStore *store);

    bool lookup(const QUrl &origin, QWebEnginePermission::PermissionType type, bool *outGranted) const;
    void save(const QUrl &origin, QWebEnginePermission::PermissionType type, bool granted);
    QVector<PermissionEntry> all() const;
    void remove(const QString &origin, const QString &feature);

private:
    QSqlDatabase m_db;
    QString m_connectionName;
};