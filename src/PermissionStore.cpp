#include "PermissionStore.h"

#include <QDir>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

PermissionStore::PermissionStore(QObject *parent)
    : QObject(parent),
      m_connectionName("quanalv_perms_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dataDir + "/permissions.db");

    if (m_db.open()) {
        QSqlQuery q(m_db);
        q.exec(
            "CREATE TABLE IF NOT EXISTS permissions ("
            "  origin TEXT NOT NULL,"
            "  feature TEXT NOT NULL,"
            "  granted INTEGER NOT NULL,"
            "  PRIMARY KEY (origin, feature)"
            ")"
        );
    }
}

PermissionStore::~PermissionStore() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString PermissionStore::featureKey(QWebEnginePage::Feature feature) {
    switch (feature) {
    case QWebEnginePage::Notifications: return "notifications";
    case QWebEnginePage::Geolocation: return "geolocation";
    case QWebEnginePage::MediaAudioCapture: return "mic";
    case QWebEnginePage::MediaVideoCapture: return "camera";
    case QWebEnginePage::MediaAudioVideoCapture: return "camera_mic";
    default: return QString();
    }
}

QString PermissionStore::featureLabel(QWebEnginePage::Feature feature) {
    switch (feature) {
    case QWebEnginePage::Notifications: return "Notifications";
    case QWebEnginePage::Geolocation: return "Location";
    case QWebEnginePage::MediaAudioCapture: return "Microphone";
    case QWebEnginePage::MediaVideoCapture: return "Camera";
    case QWebEnginePage::MediaAudioVideoCapture: return "Camera and Microphone";
    default: return "Site feature";
    }
}

bool PermissionStore::lookup(const QUrl &origin,
                             QWebEnginePage::Feature feature,
                             bool *outGranted) const {
    const QString key = featureKey(feature);
    if (!m_db.isOpen() || key.isEmpty() || origin.host().isEmpty()) {
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare("SELECT granted FROM permissions WHERE origin = ? AND feature = ? LIMIT 1");
    q.addBindValue(origin.toString(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment));
    q.addBindValue(key);
    if (q.exec() && q.next()) {
        if (outGranted) {
            *outGranted = q.value(0).toInt() != 0;
        }
        return true;
    }
    return false;
}

void PermissionStore::save(const QUrl &origin, QWebEnginePage::Feature feature, bool granted) {
    const QString key = featureKey(feature);
    if (!m_db.isOpen() || key.isEmpty() || origin.host().isEmpty()) {
        return;
    }
    QSqlQuery q(m_db);
    q.prepare("INSERT OR REPLACE INTO permissions (origin, feature, granted) VALUES (?, ?, ?)");
    q.addBindValue(origin.toString(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment));
    q.addBindValue(key);
    q.addBindValue(granted ? 1 : 0);
    q.exec();
}

QVector<PermissionEntry> PermissionStore::all() const {
    QVector<PermissionEntry> list;
    if (!m_db.isOpen()) {
        return list;
    }
    QSqlQuery q(m_db);
    if (q.exec("SELECT origin, feature, granted FROM permissions ORDER BY origin ASC")) {
        while (q.next()) {
            list.push_back({q.value(0).toString(), q.value(1).toString(), q.value(2).toInt() != 0});
        }
    }
    return list;
}

void PermissionStore::remove(const QString &origin, const QString &feature) {
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM permissions WHERE origin = ? AND feature = ?");
    q.addBindValue(origin);
    q.addBindValue(feature);
    q.exec();
}