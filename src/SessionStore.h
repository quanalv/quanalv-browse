#pragma once

#include <QList>
#include <QString>
#include <QUrl>

struct SavedSession {
    QList<QUrl> tabs;
    int activeIndex = 0;
};

class SessionStore {
public:
    static SavedSession load();
    static void save(const QList<QUrl> &tabs, int activeIndex);
    static void clear();

private:
    static QString filePath();
};