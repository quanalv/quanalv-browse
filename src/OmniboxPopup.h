#pragma once

#include <QListWidget>
#include <QPointer>
#include <QUrl>

class BookmarkStore;
class HistoryStore;
class QEvent;
class QLineEdit;

// Frameless 0px Light Mode autocomplete dropdown positioned directly below
// m_addressBar, querying BookmarkStore and HistoryStore (up to 8 unique URLs).
class OmniboxPopup : public QListWidget {
    Q_OBJECT

public:
    OmniboxPopup(QLineEdit *addressBar,
                 BookmarkStore *bookmarks,
                 HistoryStore *history,
                 QWidget *parent = nullptr);
    ~OmniboxPopup() override;

signals:
    void urlSelected(const QUrl &url);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateSuggestions(const QString &query);
    void repositionAndShow();
    void activateItem(QListWidgetItem *item);

    QPointer<QLineEdit> m_addressBar;
    QPointer<BookmarkStore> m_bookmarks;
    QPointer<HistoryStore> m_history;
    QPointer<QWidget> m_hostWindow;

    static constexpr int kMaxResults = 8;
};
