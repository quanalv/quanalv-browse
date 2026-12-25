#include "BookmarkStore.h"

#include <QDir>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

BookmarkStore::BookmarkStore(QObject *parent)
    : QObject(parent),
      m_connectionName("quanalv_bookmarks_" + QUuid::createUuid().toString()) {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);

    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(dataDir + "/bookmarks.db");

    if (m_db.open()) {
        QSqlQuery query(m_db);
        query.exec(
            "CREATE TABLE IF NOT EXISTS bookmarks ("
            "  url TEXT PRIMARY KEY,"
            "  title TEXT NOT NULL,"
            "  created_at INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
            ")"
        );
    }
}

BookmarkStore::~BookmarkStore() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool BookmarkStore::isBookmarked(const QUrl &url) const {
    if (!m_db.isOpen() || url.isEmpty()) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("SELECT 1 FROM bookmarks WHERE url = ? LIMIT 1");
    query.addBindValue(url.toString());
    return query.exec() && query.next();
}

bool BookmarkStore::toggle(const QString &title, const QUrl &url) {
    if (!m_db.isOpen() || url.isEmpty()) {
        return false;
    }
    QSqlQuery query(m_db);
    if (isBookmarked(url)) {
        query.prepare("DELETE FROM bookmarks WHERE url = ?");
        query.addBindValue(url.toString());
        query.exec();
        emit bookmarksChanged();
        return false;
    }

    const QString cleanTitle = title.trimmed().isEmpty() ? url.host() : title.trimmed();
    query.prepare("INSERT OR REPLACE INTO bookmarks (url, title) VALUES (?, ?)");
    query.addBindValue(url.toString());
    query.addBindValue(cleanTitle);
    query.exec();
    emit bookmarksChanged();
    return true;
}

QVector<BookmarkItem> BookmarkStore::all() const {
    QVector<BookmarkItem> items;
    if (!m_db.isOpen()) {
        return items;
    }
    QSqlQuery query(m_db);
    if (query.exec("SELECT title, url FROM bookmarks ORDER BY created_at DESC")) {
        while (query.next()) {
            items.push_back({query.value(0).toString(), QUrl(query.value(1).toString())});
        }
    }
    return items;
}
