#include "HistoryStore.h"

#include <QDir>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

HistoryStore::HistoryStore(QObject *parent)
    : QObject(parent),
      m_connectionName("quanalv_history_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dataDir + "/history.db");

    if (m_db.open()) {
        QSqlQuery query(m_db);
        query.exec(
            "CREATE TABLE IF NOT EXISTS history ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  url TEXT NOT NULL,"
            "  title TEXT NOT NULL,"
            "  visited_at INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
            ")"
        );
    }
}

HistoryStore::~HistoryStore() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

void HistoryStore::record(const QString &title, const QUrl &url) {
    if (!m_db.isOpen() || url.isEmpty()) {
        return;
    }
    const QString scheme = url.scheme();
    if (scheme == "about" || scheme == "qbrowse" || scheme == "chrome") {
        return;
    }
    const QString cleanTitle = title.trimmed().isEmpty() ? url.host() : title.trimmed();
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO history (url, title) VALUES (?, ?)");
    query.addBindValue(url.toString());
    query.addBindValue(cleanTitle);
    query.exec();
}

QVector<HistoryItem> HistoryStore::recent(int limit) const {
    QVector<HistoryItem> items;
    if (!m_db.isOpen()) {
        return items;
    }
    QSqlQuery query(m_db);
    query.prepare("SELECT title, url FROM history ORDER BY id DESC LIMIT ?");
    query.addBindValue(limit);
    if (query.exec()) {
        while (query.next()) {
            items.push_back({query.value(0).toString(), QUrl(query.value(1).toString())});
        }
    }
    return items;
}

void HistoryStore::clear() {
    if (!m_db.isOpen()) {
        return;
    }
    QSqlQuery query(m_db);
    query.exec("DELETE FROM history");
}