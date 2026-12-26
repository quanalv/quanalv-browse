#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QUrl>
#include <QVector>
#include <QWebEnginePage>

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

    static QString featureKey(QWebEnginePage::Feature feature);
    static QString featureLabel(QWebEnginePage::Feature feature);

    bool lookup(const QUrl &origin, QWebEnginePage::Feature feature, bool *outGranted) const;
    void save(const QUrl &origin, QWebEnginePage::Feature feature, bool granted);
    QVector<PermissionEntry> all() const;
    void remove(const QString &origin, const QString &feature);

private:
    QSqlDatabase m_db;
    QString m_connectionName;
};