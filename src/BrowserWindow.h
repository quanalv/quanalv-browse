#pragma once

#include <QMainWindow>
#include <QLineEdit>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QWebEngineProfile>
#include <QWebEngineView>

class BookmarkStore;
class HistoryStore;

class BrowserWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit BrowserWindow(QWidget *parent = nullptr);

private slots:
    void addNewTab(const QUrl &url = QUrl("https://duckduckgo.com"));
    void closeTab(int index);
    void navigateFromAddressBar();
    void syncToolbarWithCurrentTab();
    void toggleDevTools();
    void openHistoryPage();

private:
    QWebEngineView *currentView() const;
    QUrl normalizeInput(const QString &text) const;
    void updateStarButton();

    QWebEngineProfile *m_profile = nullptr;
    BookmarkStore *m_bookmarks = nullptr;
    HistoryStore *m_history = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLineEdit *m_addressBar = nullptr;
    QToolButton *m_starBtn = nullptr;
    QToolBar *m_bookmarksBar = nullptr;
    QWebEngineView *m_devToolsView = nullptr;
};
