#pragma once

#include "BookmarkStore.h"

#include <QString>
#include <QVector>

class BookmarksPage {
public:
    static QString html(const QVector<BookmarkItem> &items, const QString &notice = QString());
    static QString exportNetscapeHtml(const QVector<BookmarkItem> &items);
    static QVector<BookmarkItem> parseNetscapeHtml(const QString &content);
};