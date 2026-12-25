#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QUrl>
#include <QVector>

struct BookmarkItem {
    QString title;
    QUrl url;
};

class BookmarkStore : public QObject {
    Q_OBJECT

public:
    explicit BookmarkStore(QObject *parent = nullptr);
    ~BookmarkStore() override;

    bool isBookmarked(const QUrl &url) const;
    bool toggle(const QString &title, const QUrl &url);
    QVector<BookmarkItem> all() const;

signals:
    void bookmarksChanged();

private:
    QSqlDatabase m_db;
    QString m_connectionName;
};
