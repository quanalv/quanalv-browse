#pragma once

#include <QMainWindow>
#include <QLineEdit>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QWebEngineProfile>
#include <QWebEngineView>
#include "Theme.h"

class AdBlocker;
class BookmarkStore;
class PermissionStore;
class CookieManager;
class DownloadManager;
class DownloadStore;
class FindBar;
class FullscreenController;
class HistoryStore;
class TabPinManager;
class TabShortcuts;
class OmniboxPopup;
class PrintHelper;
class PasswordStore;

class BrowserWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit BrowserWindow(bool incognito = false, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addNewTab(const QUrl &url = QUrl());
    void closeTab(int index);
    void navigateFromAddressBar();
    void syncToolbarWithCurrentTab();
    void toggleDevTools();
    void openBookmarksPage();
    void openCookiesPage();
    void openSettingsPage();
    void openUpdatesPage();
    void openHistoryPage();
    void openDownloadsPage();
    void openPasswordsPage();

private:
    QWebEngineView *currentView() const;
    QUrl normalizeInput(const QString &text) const;
    void updateStarButton();
    void applyTheme(const QString &themeKey, QWebEngineView *skipSettingsView = nullptr);
    void applyThemeToView(QWebEngineView *view, bool dark, QWebEngineView *skipSettingsView = nullptr);

    bool m_incognito = false;
    bool m_applyingTheme = false;
    Theme::ChromeWidgets m_chrome;
    QWebEngineProfile *m_profile = nullptr;
    AdBlocker *m_adBlocker = nullptr;
    BookmarkStore *m_bookmarks = nullptr;
    PermissionStore *m_permissions = nullptr;
    CookieManager *m_cookies = nullptr;
    HistoryStore *m_history = nullptr;
    DownloadManager *m_downloads = nullptr;
    DownloadStore *m_downloadStore = nullptr;
    PasswordStore *m_passwords = nullptr;
    QTabWidget *m_tabs = nullptr;
    TabPinManager *m_tabPinManager = nullptr;
    QLineEdit *m_addressBar = nullptr;
    OmniboxPopup *m_omniboxPopup = nullptr;
    QToolButton *m_starBtn = nullptr;
    QToolBar *m_bookmarksBar = nullptr;
    FindBar *m_findBar = nullptr;
    TabShortcuts *m_tabShortcuts = nullptr;
    FullscreenController *m_fullscreen = nullptr;
    PrintHelper *m_printHelper = nullptr;
    QWebEngineView *m_devToolsView = nullptr;
};
