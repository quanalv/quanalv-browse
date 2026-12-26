#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QUrl>
#include <QVector>

struct HistoryItem {
    QString title;
    QUrl url;
};

class HistoryStore : public QObject {
    Q_OBJECT

public:
    explicit HistoryStore(QObject *parent = nullptr);
    ~HistoryStore() override;

    void record(const QString &title, const QUrl &url);
    QVector<HistoryItem> recent(int limit = 200) const;
    void clear();

private:
    QSqlDatabase m_db;
    QString m_connectionName;
};