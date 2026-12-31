#include <QApplication>
#include <QSettings>
#include <QTimer>
#include "UpdatesPage.h"
#include <QCoreApplication>
#include "ToolbarPolish.h"
#include <QTabBar>
#include <QStyle>
#include <QSizePolicy>
#include <QProgressBar>
#include <QFrame>
#include "TabWebPage.h"
#include "SessionStore.h"
#include <QCloseEvent>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include "PermissionStore.h"
#include <QMessageBox>
#include "BookmarksPage.h"
#include <QFile>
#include <QFileDialog>
#include "CookieManager.h"
#include <QMessageBox>
#include <functional>
#include "BrowserWindow.h"
#include "SettingsPage.h"
#include "Theme.h"
#include <QGuiApplication>
#include <QStyleHints>
namespace {
QString themeQbrowseHtml(QString html) {
    const Theme::Mode mode = Theme::parseMode(SettingsPage::load().theme);
    const bool dark = (mode == Theme::Mode::Dark) ||
        (mode == Theme::Mode::System &&
         QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
    if (!dark) {
        return html;
    }
    const QString darkCss = QStringLiteral(
        "<style>"
        "html, body, .app, .main { background: #1C1C1C !important; color: #F2F2F2 !important; }"
        ".topbar, .sidebar, .row, .item { background: #242424 !important; color: #F2F2F2 !important; border-color: #383838 !important; }"
        ".section-head, .list-head, .notice { background: #2A2A2A !important; color: #E5E5E5 !important; border-color: #383838 !important; }"
        ".brand, .label, .title, h1, h2, h3, a { color: #F2F2F2 !important; }"
        ".desc, .meta, .host, .val, .top-sub, p { color: #C2C2C2 !important; }"
        ".nav-item { background: #242424 !important; color: #E5E5E5 !important; border-left-color: #D4D4D4 !important; }"
        "input, select, textarea { background: #161616 !important; color: #F2F2F2 !important; border: 1px solid #3A3A3A !important; }"
        "button, .btn { background: #2A2A2A !important; color: #F2F2F2 !important; border: 1px solid #4A4A4A !important; }"
        "button:hover, .btn:hover { background: #363636 !important; }"
        "</style></head>"
    );
    return html.replace("</head>", darkCss, Qt::CaseInsensitive);
}
} // namespace
#include "AdBlocker.h"
#include "BookmarkStore.h"
#include "SettingsPage.h"
#include "SpellCheckManager.h"
#include <QPainter>
#include <QPixmap>
#include "DownloadManager.h"
#include "DownloadStore.h"
#include "FindBar.h"
#include "FullscreenController.h"
#include "CrashPage.h"
#include "HistoryStore.h"
#include "TabPinManager.h"
#include "TabShortcuts.h"
#include "WebContextMenu.h"
#include "OmniboxPopup.h"
#include "SecurityPrompts.h"
#include "PrintHelper.h"
#include "TabAudioController.h"
#include "PasswordStore.h"
#include "ViewSourceHelper.h"
#include "ProfileManager.h"
#include "NewTabPage.h"
#include "Theme.h"

#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QShortcut>
#include <QSize>
#include <QStandardPaths>
#include <QStyleHints>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QWebEnginePage>
#include <QWebEnginePermission>
#include <QWebEngineSettings>
#include <functional>
#include <memory>

BrowserWindow::BrowserWindow(bool incognito, QWidget *parent) : QMainWindow(parent), m_incognito(incognito) {
    const BrowserProfile activeProf = ProfileManager::activeProfile();
    setWindowTitle(m_incognito
        ? QString("Quanalv Browse (Private - %1)").arg(activeProf.name)
        : QString("Quanalv Browse - %1").arg(activeProf.name));

    const QString dataDir = ProfileManager::activeDataDir();
    QDir().mkpath(dataDir + "/profile");
    QDir().mkpath(dataDir + "/cache");

    m_profile = new QWebEngineProfile("Quanalv_" + activeProf.id, this);
    m_profile->setPersistentStoragePath(dataDir + "/profile");
    m_profile->setCachePath(dataDir + "/cache");
    m_profile->setPersistentCookiesPolicy(
        QWebEngineProfile::ForcePersistentCookies);
    {
        const BrowserSettings initialSettings = SettingsPage::load();
        SpellCheckManager::apply(
            m_profile,
            initialSettings.spellCheckEnabled,
            initialSettings.spellCheckLanguage
        );
    }

    m_adBlocker = new AdBlocker(this);
    m_profile->setUrlRequestInterceptor(m_adBlocker);

    m_bookmarks = new BookmarkStore(this);
    m_permissions = new PermissionStore(this);
    m_cookies = new CookieManager(m_profile, m_profile && m_profile->isOffTheRecord(), this);
    m_history = new HistoryStore(this);
    m_passwords = new PasswordStore(m_incognito, this);
    m_downloads = new DownloadManager(this);
    connect(m_profile, &QWebEngineProfile::downloadRequested,
            m_downloads, &DownloadManager::handleDownload);

    auto *toolbar = addToolBar("Navigation");
    toolbar->setMovable(false);
    toolbar->setStyleSheet(Theme::toolbarStyleSheet());

    auto *backBtn = new QToolButton(this);
    backBtn->setText("<");
    connect(backBtn, &QToolButton::clicked, this, [this]() {
        if (auto *v = currentView()) v->back();
    });

    auto *forwardBtn = new QToolButton(this);
    forwardBtn->setText(">");
    connect(forwardBtn, &QToolButton::clicked, this, [this]() {
        if (auto *v = currentView()) v->forward();
    });

    auto *reloadBtn = new QToolButton(this);
    reloadBtn->setText("Reload");
    connect(reloadBtn, &QToolButton::clicked, this, [this]() {
        if (auto *v = currentView()) v->reload();
    });

    m_addressBar = new QLineEdit(this);
    m_addressBar->setPlaceholderText("Enter URL or search...");
    connect(m_addressBar, &QLineEdit::returnPressed,
            this, &BrowserWindow::navigateFromAddressBar);

    m_starBtn = new QToolButton(this);
    m_starBtn->setToolTip("Bookmark this page"); m_starBtn->setIconSize(QSize(16, 16));
    connect(m_starBtn, &QToolButton::clicked, this, [this]() {
        if (auto *v = currentView()) {
            if (NewTabPage::isNewTabUrl(v->url())) {
                return;
            }
            m_bookmarks->toggle(v->title(), v->url());
            updateStarButton();
        }
    });

    auto *newTabBtn = new QToolButton(this);
    newTabBtn->setText("+");
    connect(newTabBtn, &QToolButton::clicked, this, [this]() {
        addNewTab();
    });

    toolbar->addWidget(backBtn);
    toolbar->addWidget(forwardBtn);
    toolbar->addWidget(reloadBtn);
    toolbar->addWidget(m_addressBar);
        auto *bookmarksMgrBtn = new QToolButton(this);
    bookmarksMgrBtn->setToolTip("Bookmarks (qbrowse://bookmarks)");
    bookmarksMgrBtn->setIconSize(QSize(16, 16));
    {
        QPixmap px(16, 16);
        px.fill(Qt::transparent);
        QPainter p(&px);
        p.setRenderHint(QPainter::Antialiasing);
        QPolygonF ribbon;
        ribbon << QPointF(4, 2) << QPointF(12, 2) << QPointF(12, 14)
               << QPointF(8, 10.8) << QPointF(4, 14);
        p.setPen(QPen(QColor("#0B192C"), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolygon(ribbon);
        bookmarksMgrBtn->setIcon(QIcon(px));
    }
    connect(bookmarksMgrBtn, &QToolButton::clicked, this, &BrowserWindow::openBookmarksPage);
    toolbar->addWidget(bookmarksMgrBtn);
    toolbar->addWidget(m_starBtn);
    auto *historyBtn = new QToolButton(this);
    historyBtn->setToolTip("History");
    historyBtn->setIconSize(QSize(16, 16));
    {
        QPixmap px(16, 16);
        px.fill(Qt::transparent);
        QPainter p(&px);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#1F2937"), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawEllipse(QRectF(2, 2, 12, 12));
        p.drawLine(QPointF(8, 5), QPointF(8, 8.2));
        p.drawLine(QPointF(8, 8.2), QPointF(10.5, 9.8));
        historyBtn->setIcon(QIcon(px));
    }
    connect(historyBtn, &QToolButton::clicked, this, &BrowserWindow::openHistoryPage);
    toolbar->addWidget(historyBtn);

    auto *downloadsBtn = new QToolButton(this);
    downloadsBtn->setToolTip("Downloads");
    downloadsBtn->setIconSize(QSize(16, 16));
    {
        QPixmap px(16, 16);
        px.fill(Qt::transparent);
        QPainter p(&px);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#1F2937"), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(8, 2.5), QPointF(8, 10.5));
        p.drawLine(QPointF(5, 7.8), QPointF(8, 10.8));
        p.drawLine(QPointF(11, 7.8), QPointF(8, 10.8));
        p.drawLine(QPointF(3, 13.5), QPointF(13, 13.5));
        downloadsBtn->setIcon(QIcon(px));
    }
    connect(downloadsBtn, &QToolButton::clicked, this, &BrowserWindow::openDownloadsPage);
    toolbar->addWidget(downloadsBtn);

        auto *settingsBtn = new QToolButton(this);
    settingsBtn->setToolTip("Settings (qbrowse://settings)");
    settingsBtn->setIconSize(QSize(16, 16));
    {
        QPixmap px(16, 16);
        px.fill(Qt::transparent);
        QPainter p(&px);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#0B192C"), 1.5));
        p.drawEllipse(QRectF(5, 5, 6, 6));
        p.drawEllipse(QRectF(2.5, 2.5, 11, 11));
        settingsBtn->setIcon(QIcon(px));
    }
    connect(settingsBtn, &QToolButton::clicked, this, &BrowserWindow::openSettingsPage);
        auto *privateBtn = new QToolButton(this);
    privateBtn->setText("Private");
    privateBtn->setToolTip("New Private Window (Ctrl+Shift+N)");
    connect(privateBtn, &QToolButton::clicked, this, []() {
        auto *win = new BrowserWindow(true);
        win->setAttribute(Qt::WA_DeleteOnClose);
        win->resize(1280, 800);
        win->show();
    });
    new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), this, []() {
        auto *win = new BrowserWindow(true);
        win->setAttribute(Qt::WA_DeleteOnClose);
        win->resize(1280, 800);
        win->show();
    });
    toolbar->addWidget(newTabBtn);
    toolbar->addWidget(m_adBlocker->createToolbarButton(this));
    toolbar->addWidget(m_passwords->createToolbarButton(this, [this]() { openPasswordsPage(); }));
    toolbar->addWidget(privateBtn);
    toolbar->addWidget(settingsBtn);

    addToolBarBreak(Qt::TopToolBarArea);
    m_bookmarksBar = addToolBar("Bookmarks");
    m_bookmarksBar->setMovable(false);
    m_bookmarksBar->setStyleSheet(Theme::bookmarksBarStyleSheet());

    auto rebuildBookmarks = [this]() {
        m_bookmarksBar->clear();
        for (const BookmarkItem &item : m_bookmarks->all()) {
            auto *btn = new QToolButton(m_bookmarksBar);
            btn->setText(item.title.left(20));
            btn->setToolTip(item.url.toString());
            connect(btn, &QToolButton::clicked, this, [this, url = item.url]() {
                if (auto *v = currentView()) v->setUrl(url);
            });
            m_bookmarksBar->addWidget(btn);
        }
        updateStarButton();
    };
    connect(m_bookmarks, &BookmarkStore::bookmarksChanged, this, rebuildBookmarks);
    rebuildBookmarks();
    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setDocumentMode(true);
    m_tabs->setObjectName("quanalvTabs");
    auto *centralHost = new QWidget(this);
    auto *centralLayout = new QVBoxLayout(centralHost);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(m_tabs, 1);
        centralHost = new QWidget(this);
    centralHost->setObjectName("quanalvCentralHost");
    centralLayout = new QVBoxLayout(centralHost);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    auto *urlBand = new QWidget(centralHost);
    urlBand->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    urlBand->setFixedHeight(34);
    urlBand->setStyleSheet("background: #FFFFFF; border-bottom: 1px solid #CBD5E1;");
    auto *urlLayout = new QHBoxLayout(urlBand);
    urlLayout->setContentsMargins(6, 3, 6, 3);
    urlLayout->setSpacing(0);
    m_addressBar->setParent(urlBand);
    m_addressBar->setFixedHeight(26);
    m_addressBar->setObjectName("quanalvAddressBar");
    m_addressBar->setVisible(true);
    m_addressBar->show();
        const QString logoPath = QCoreApplication::applicationDirPath() + "/resources/quanalv-browse.png";
    const QIcon appLogo(QPixmap(logoPath).isNull() ? QPixmap("resources/quanalv-browse.png") : QPixmap(logoPath));
    if (!appLogo.isNull()) {
        setWindowIcon(appLogo);
    }
    auto *logoBadge = new QLabel(urlBand);
    logoBadge->setObjectName("quanalvLogoBadge");
    logoBadge->setFixedSize(26, 26);
    logoBadge->setScaledContents(true);
    if (!appLogo.isNull()) {
        logoBadge->setPixmap(appLogo.pixmap(26, 26));
    }
    urlLayout->addWidget(logoBadge);
    urlLayout->addSpacing(6);
    urlLayout->addWidget(m_addressBar, 1);
    m_omniboxPopup = new OmniboxPopup(m_addressBar, m_bookmarks, m_history, this);
    connect(m_omniboxPopup, &OmniboxPopup::urlSelected, this, [this](const QUrl &url) {
        if (auto *v = currentView()) {
            v->setUrl(url);
        }
    });

    auto *actionBar = new QWidget(centralHost);
    actionBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    actionBar->setFixedHeight(48);
    actionBar->setObjectName("quanalvBottomBar");
    auto *actionLayout = new QHBoxLayout(actionBar);
    actionLayout->setContentsMargins(6, 3, 6, 3);
    actionLayout->setSpacing(4);

    QList<QToolButton *> primaryBtns;
    QList<QToolButton *> otherBtns;
    for (QToolButton *b : toolbar->findChildren<QToolButton *>()) {
        const QString tip = b->toolTip().toLower();
        const QString txt = b->text().trimmed();
        if (txt == "<" || tip.contains("back")) {
            b->setText("Back");
            b->setIcon(ToolbarPolish::navArrowIcon(false));
            primaryBtns.push_back(b);
        } else if (txt == ">" || tip.contains("forward")) {
            b->setText("Forward");
            b->setIcon(ToolbarPolish::navArrowIcon(true));
            primaryBtns.push_back(b);
        } else if (txt.compare("Reload", Qt::CaseInsensitive) == 0 || tip.contains("reload") || tip.contains("refresh")) {
            b->setText("Reload");
            b->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
            primaryBtns.push_back(b);
        } else {
            if (tip.contains("remove bookmark") || tip.contains("bookmark this")) {
                b->setText("Star");
                b->setIcon(ToolbarPolish::actionIcon("star"));
            } else if (tip.contains("qbrowse://bookmarks")) {
                b->setText("Bookmarks");
                b->setIcon(ToolbarPolish::actionIcon("bookmarks"));
            } else if (tip == "history" || txt.compare("History", Qt::CaseInsensitive) == 0) {
                b->setText("History");
                b->setIcon(ToolbarPolish::actionIcon("history"));
            } else if (tip.contains("download")) {
                b->setText("Downloads");
                b->setIcon(ToolbarPolish::actionIcon("downloads"));
            } else if (txt == "+" || tip.contains("new tab")) {
                b->setText("New Tab");
                b->setIcon(ToolbarPolish::actionIcon("newtab"));
            } else if (tip.contains("private")) {
                b->setText("Private");
                b->setIcon(ToolbarPolish::actionIcon("private"));
            } else if (tip.contains("settings")) {
                b->setText("Settings");
                b->setIcon(ToolbarPolish::actionIcon("settings"));
            }
            if (!b->text().trimmed().isEmpty() || !b->icon().isNull()) { otherBtns.push_back(b); } else { b->hide(); }
        }
    }

    for (QToolButton *b : primaryBtns) {
        b->setParent(actionBar);
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setIconSize(QSize(16, 16));
        b->setFixedSize(68, 42);
        b->setStyleSheet(
            "QToolButton { "
            "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5C8EC4, stop:0.5 #2F66A3, stop:1 #1B4370); "
            "  color: #FFFFFF; font-size: 10px; font-weight: 700; border-radius: 0px; padding: 2px 4px; "
            "  border-top: 1px solid #BBD6F2; border-left: 1px solid #BBD6F2; "
            "  border-right: 1px solid #0B192C; border-bottom: 1px solid #0B192C; "
            "}"
            "QToolButton:hover { background: #2F66A3; }"
        );
        b->setVisible(true);
        b->show();
        actionLayout->addWidget(b);
    }

    auto *divider = new QFrame(actionBar);
    divider->setFrameShape(QFrame::VLine);
    divider->setStyleSheet("color: #CBD5E1; margin: 4px 6px;");
    actionLayout->addWidget(divider);
    actionLayout->addStretch(1);

        for (QToolButton *b : otherBtns) {
        b->setParent(actionBar);
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setIconSize(QSize(16, 16));
        b->setFixedHeight(42);
        b->setMinimumWidth(64);
        b->setVisible(true);
        b->show();
        actionLayout->addWidget(b);
    }

    removeToolBar(toolbar);
    toolbar->hide();
    removeToolBar(m_bookmarksBar);
    m_bookmarksBar->setStyleSheet("QToolBar { background: #F8FAFC; border-bottom: 1px solid #CBD5E1; padding: 2px 6px; }");
    m_bookmarksBar->setVisible(SettingsPage::load().showBookmarksBar && !m_bookmarksBar->actions().isEmpty());

    m_tabs->setTabPosition(QTabWidget::North);
    m_tabs->setDocumentMode(false);
    m_tabs->tabBar()->setDrawBase(false);
    m_tabs->tabBar()->setExpanding(false);
    m_tabs->tabBar()->setElideMode(Qt::ElideRight);
    m_tabs->setObjectName("quanalvTabs");

    auto *loadBar = new QProgressBar(centralHost);
    loadBar->setObjectName("quanalvLoadBar");
    loadBar->setFixedHeight(3);
    loadBar->setTextVisible(false);
    loadBar->setRange(0, 100);
    loadBar->setStyleSheet(
        "QProgressBar { border: none; background: #E2E8F0; }"
        "QProgressBar::chunk { background: #102542; }"
    );
    loadBar->hide();

    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_T), this, [this]() { addNewTab(); });
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_L), this, [this]() { if (m_addressBar) { m_addressBar->setFocus(); m_addressBar->selectAll(); } });
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_W), this, [this]() {
        if (!m_tabs || m_tabs->count() == 0) { return; }
        const int idx = m_tabs->currentIndex();
        if (m_tabs->count() == 1) { addNewTab(); }
        if (QWidget *w = m_tabs->widget(idx)) {
            m_tabs->removeTab(idx);
            w->deleteLater();
        }
    });

    m_chrome.centralHost = centralHost;
    m_chrome.urlBand = urlBand;
    m_chrome.addressBar = m_addressBar;
    m_chrome.actionBar = actionBar;
    m_chrome.actionButtons = otherBtns;
    m_chrome.bookmarksBar = m_bookmarksBar;
    m_chrome.tabs = m_tabs;
    m_chrome.loadBar = loadBar;
    applyTheme(SettingsPage::load().theme);
    if (QStyleHints *hints = QGuiApplication::styleHints()) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
            if (!m_applyingTheme && Theme::parseMode(SettingsPage::load().theme) == Theme::Mode::System) {
                applyTheme(QStringLiteral("system"));
            }
        });
    }

    centralLayout->addWidget(urlBand);
    centralLayout->addWidget(actionBar);
    centralLayout->addWidget(m_bookmarksBar);
    centralLayout->addWidget(loadBar);
    centralLayout->addWidget(m_tabs, 1);
    m_downloadStore = new DownloadStore(
        m_downloads,
        [this]() { openDownloadsPage(); },
        centralHost,
        this
    );
    centralLayout->addWidget(m_downloadStore->barWidget());
        setCentralWidget(centralHost);
    QTimer::singleShot(0, this, [this]() {
        QString updatedHtml;
        if (UpdatesPage::consumeCompletedUpdate(&updatedHtml) && m_tabs) {
            auto *doneView = new QWebEngineView(this);
            doneView->setPage(new QWebEnginePage(m_profile, doneView));
            const int doneIdx = m_tabs->addTab(doneView, "Update Complete");
            m_tabs->setCurrentIndex(doneIdx);
            if (m_addressBar) {
                m_addressBar->setText("qbrowse://updates");
            }
            doneView->setHtml(updatedHtml, QUrl("qbrowse://updates"));
        }
    });

    m_findBar = new FindBar([this]() { return currentView(); }, centralHost);
    centralLayout->addWidget(m_findBar);
    setCentralWidget(centralHost);

    FindBar::installShortcuts(this, m_findBar, [this]() { return currentView(); });
    m_fullscreen = new FullscreenController(
        this,
        m_profile,
        {urlBand, actionBar, m_bookmarksBar, m_tabs->tabBar()},
        this
    );

    connect(m_tabs, &QTabWidget::tabCloseRequested,
            this, &BrowserWindow::closeTab);
    connect(m_tabs, &QTabWidget::currentChanged,
            this, &BrowserWindow::syncToolbarWithCurrentTab);

    m_tabPinManager = new TabPinManager(m_tabs, this);
    m_tabShortcuts = new TabShortcuts(
        this,
        m_tabs,
        m_addressBar,
        [this](const QUrl &url) { addNewTab(url); },
        [this](int idx) { closeTab(idx); },
        this
    );

    new QShortcut(QKeySequence(Qt::Key_F12), this, [this]() {
        toggleDevTools();
    });

    m_printHelper = new PrintHelper(this, [this]() { return currentView(); }, this);
    ViewSourceHelper::installShortcut(
        this,
        [this]() { return currentView(); },
        [this](const QUrl &srcUrl) { addNewTab(srcUrl); }
    );

    if (!m_incognito && SettingsPage::load().restoreSession) {
        const SavedSession saved = SessionStore::load();
        if (!saved.tabs.isEmpty()) {
            for (const QUrl &tabUrl : saved.tabs) {
                addNewTab(tabUrl);
            }
            if (saved.activeIndex >= 0 && saved.activeIndex < m_tabs->count()) {
                m_tabs->setCurrentIndex(saved.activeIndex);
            }
        } else {
            addNewTab();
        }
    } else {
        addNewTab();
    }
}

void BrowserWindow::addNewTab(const QUrl &url) {
    auto *view = new QWebEngineView(this);
        auto *page = new TabWebPage(
        m_profile,
        [this](bool switchToTab) -> QWebEnginePage * {
            const int prevIdx = m_tabs ? m_tabs->currentIndex() : -1;
            addNewTab(QUrl());
            auto *created = currentView();
            if (!switchToTab && m_tabs && prevIdx >= 0) {
                m_tabs->setCurrentIndex(prevIdx);
            }
            return created ? created->page() : nullptr;
        },
        view
    );
    view->setPage(page);
    {
        const bool dark = Theme::isDarkActive(Theme::parseMode(SettingsPage::load().theme));
        applyThemeToView(view, dark);
    }
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &) {
        if (!view || !view->page()) {
            return;
        }
        const bool dark = Theme::isDarkActive(Theme::parseMode(SettingsPage::load().theme));
        const QUrl u = view->url();
        const bool internalThemed =
            NewTabPage::isNewTabUrl(u) ||
            (u.scheme() == "qbrowse" && u.host() == "settings");
        view->page()->settings()->setAttribute(
            QWebEngineSettings::ForceDarkMode, dark && !internalThemed);
    });
    connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok) {
        if (!ok || !view || !view->page()) {
            return;
        }
        const bool dark = Theme::isDarkActive(Theme::parseMode(SettingsPage::load().theme));
        if (NewTabPage::isNewTabUrl(view->url())) {
            view->page()->settings()->setAttribute(QWebEngineSettings::ForceDarkMode, false);
            view->page()->runJavaScript(dark
                ? QStringLiteral("document.documentElement.setAttribute('data-theme','dark');")
                : QStringLiteral("document.documentElement.setAttribute('data-theme','light');"));
        }
    });
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }
    WebContextMenu::attach(
        view,
        [this](const QUrl &linkUrl) { addNewTab(linkUrl); },
        [this]() {
            if (!m_devToolsView || !m_devToolsView->isVisible()) {
                toggleDevTools();
            } else {
                m_devToolsView->raise();
            }
        }
    );
    CrashPage::attach(view, page);
    SecurityPrompts::attach(view, page);
    if (m_printHelper) {
        m_printHelper->attachPage(page);
    }
    if (m_passwords) {
        m_passwords->attachView(view, centralWidget());
    }
    connect(page, &QWebEnginePage::permissionRequested, this,
            [this, view](QWebEnginePermission permission) {
        const QUrl origin = permission.origin();
        const QWebEnginePermission::PermissionType permType = permission.permissionType();
        const QString featKey = PermissionStore::featureKey(permType);
        if (featKey.isEmpty()) {
            permission.deny();
            return;
        }
        bool remembered = false;
        if (m_permissions && m_permissions->lookup(origin, permType, &remembered)) {
            if (remembered) {
                permission.grant();
            } else {
                permission.deny();
            }
            return;
        }

        const QString originKey =
            origin.toString(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment);

        auto *bar = new QWidget(centralWidget());
        bar->setStyleSheet(
            "background: #F5F7FB; border-top: 1px solid #CBD5E1;"
        );
        auto *layout = new QHBoxLayout(bar);
        layout->setContentsMargins(12, 7, 12, 7);
        layout->setSpacing(8);
        auto *row = bar;

        auto *label = new QLabel(
            QString("%1 wants to use %2").arg(origin.host(), PermissionStore::featureLabel(permType)),
            row
        );
        label->setStyleSheet("color: #0B192C; background: transparent; font-size: 13px; font-weight: 600;");

        auto *allowBtn = new QPushButton("Allow", row);
        allowBtn->setStyleSheet(
            "QPushButton { background: #102542; color: #FFFFFF; border: 1px solid #0B192C; "
            "border-radius: 0px; padding: 5px 14px; font-size: 12px; font-weight: 600; }"
            "QPushButton:hover { background: #1E3A5F; }"
        );

        auto *blockBtn = new QPushButton("Block", row);
        blockBtn->setStyleSheet(
            "QPushButton { background: #FFFFFF; color: #0B192C; border: 1px solid #94A3B8; "
            "border-radius: 0px; padding: 5px 14px; font-size: 12px; font-weight: 600; }"
            "QPushButton:hover { background: #E2E8F0; }"
        );

        layout->addWidget(label);
        layout->addStretch();
        layout->addWidget(blockBtn);
        layout->addWidget(allowBtn);
        if (auto *hostLayout = qobject_cast<QVBoxLayout *>(centralWidget()->layout())) {
            hostLayout->addWidget(bar);
        }
        bar->setVisible(currentView() == view);

        auto resolved = std::make_shared<bool>(false);
        auto finish = [this, bar, permission, origin, permType, resolved](bool grant, bool persist) mutable {
            if (*resolved) {
                return;
            }
            *resolved = true;
            if (persist && m_permissions) {
                m_permissions->save(origin, permType, grant);
            }
            if (grant) {
                permission.grant();
            } else {
                permission.deny();
            }
            if (auto *hostLayout = qobject_cast<QVBoxLayout *>(centralWidget()->layout())) {
                hostLayout->removeWidget(bar);
            }
            bar->deleteLater();
        };

        connect(allowBtn, &QPushButton::clicked, bar, [finish]() mutable { finish(true, true); });
        connect(blockBtn, &QPushButton::clicked, bar, [finish]() mutable { finish(false, true); });
        connect(m_tabs, &QTabWidget::currentChanged, bar, [this, bar, view]() {
            bar->setVisible(currentView() == view);
        });
        connect(view, &QWebEngineView::urlChanged, bar, [finish, originKey](const QUrl &newUrl) mutable {
            const QString newOrigin =
                newUrl.toString(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment);
            if (newOrigin != originKey) {
                finish(false, false);
            }
        });
        connect(view, &QObject::destroyed, bar, [finish]() mutable {
            finish(false, false);
        });
    });

    view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(view, &QWidget::customContextMenuRequested, this, [this, view](const QPoint &pos) {
        QMenu *menu = view->createStandardContextMenu();
        if (!menu) {
            return;
        }
        menu->setAttribute(Qt::WA_DeleteOnClose);
        if (!view->url().host().isEmpty()) {
            menu->addSeparator();
            QAction *permsAction = menu->addAction("Site Permissions...");
            connect(permsAction, &QAction::triggered, this, [this, view]() {
                PermissionStore::showSitePermissionsDialog(this, view->page(), m_permissions);
            });
        }
        menu->popup(view->mapToGlobal(pos));
    });

    const int index = m_tabs->addTab(view, "New Tab");
    m_tabs->setCurrentIndex(index);
    TabAudioController::attach(m_tabs, view);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        if (m_tabPinManager) {
            m_tabPinManager->applyTitleForWidget(view, title);
        } else {
            const int idx = m_tabs->indexOf(view);
            if (idx >= 0) {
                m_tabs->setTabText(idx, title.isEmpty() ? "New Tab" : title.left(24));
            }
        }
        if (view == currentView()) {
            setWindowTitle(title.isEmpty() ? "Quanalv Browse" : title + " - Quanalv Browse");
        }
    });

    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            if (NewTabPage::isNewTabUrl(changedUrl)) {
                m_addressBar->clear();
            } else {
                m_addressBar->setText(changedUrl.toString());
            }
            updateStarButton();
        }
    });

    connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok) {
        if (ok && m_history && !NewTabPage::isNewTabUrl(view->url())) {
            m_history->record(view->title(), view->url());
        }
    });

    view->setUrl(url.isEmpty() ? NewTabPage::url() : url);
}

void BrowserWindow::closeTab(int index) {
    if (m_tabPinManager && m_tabPinManager->isPinned(index)) {
        return;
    }
    if (m_tabs->count() <= 1) {
        close();
        return;
    }
    QWidget *widget = m_tabs->widget(index);
    if (auto *view = qobject_cast<QWebEngineView *>(widget)) {
        if (m_tabShortcuts) {
            m_tabShortcuts->recordClosedTab(view->url());
        }
    }
    m_tabs->removeTab(index);
    delete widget;
}

void BrowserWindow::navigateFromAddressBar() {
    if (m_addressBar->text().trimmed().compare("qbrowse://updates", Qt::CaseInsensitive) == 0 || m_addressBar->text().trimmed().compare("qbrowse://updates/", Qt::CaseInsensitive) == 0) { openUpdatesPage(); return; }
    if (m_addressBar->text().trimmed().compare("qbrowse://bookmarks", Qt::CaseInsensitive) == 0 || m_addressBar->text().trimmed().compare("qbrowse://bookmarks/", Qt::CaseInsensitive) == 0) { openBookmarksPage(); return; }
    if (m_addressBar->text().trimmed().compare("qbrowse://cookies", Qt::CaseInsensitive) == 0 || m_addressBar->text().trimmed().compare("qbrowse://cookies/", Qt::CaseInsensitive) == 0) { openCookiesPage(); return; }
    if (m_addressBar->text().trimmed().compare("qbrowse://settings", Qt::CaseInsensitive) == 0 || m_addressBar->text().trimmed().compare("qbrowse://settings/", Qt::CaseInsensitive) == 0) { openSettingsPage(); return; }
    const QString raw = m_addressBar->text().trimmed();
    if (raw.compare("qbrowse://history", Qt::CaseInsensitive) == 0 ||
        raw.compare("qbrowse://history/", Qt::CaseInsensitive) == 0) {
        openHistoryPage();
        return;
    }
    if (raw.compare("qbrowse://downloads", Qt::CaseInsensitive) == 0 ||
        raw.compare("qbrowse://downloads/", Qt::CaseInsensitive) == 0) {
        openDownloadsPage();
        return;
    }
    if (raw.compare("qbrowse://passwords", Qt::CaseInsensitive) == 0 ||
        raw.compare("qbrowse://passwords/", Qt::CaseInsensitive) == 0) {
        openPasswordsPage();
        return;
    }
    const QUrl target = normalizeInput(raw);
    if (target.scheme().compare("qbrowse", Qt::CaseInsensitive) == 0) {
        if (target.host().compare("history", Qt::CaseInsensitive) == 0) {
            openHistoryPage();
            return;
        }
        if (target.host().compare("downloads", Qt::CaseInsensitive) == 0) {
            openDownloadsPage();
            return;
        }
        if (target.host().compare("passwords", Qt::CaseInsensitive) == 0) {
            openPasswordsPage();
            return;
        }
    }
    if (auto *view = currentView()) {
        view->setUrl(target);
    }
}

void BrowserWindow::syncToolbarWithCurrentTab() {
    if (auto *view = currentView()) {
        const QUrl url = view->url();
        if (NewTabPage::isNewTabUrl(url)) {
            m_addressBar->clear();
        } else {
            m_addressBar->setText(url.toString());
        }
        const QString title = view->title();
        setWindowTitle(title.isEmpty() ? "Quanalv Browse" : title + " - Quanalv Browse");
        if (m_devToolsView && m_devToolsView->isVisible()) {
            view->page()->setDevToolsPage(m_devToolsView->page());
        }
        if (m_findBar) {
            m_findBar->onActiveViewChanged();
        }
        updateStarButton();
    }
}

void BrowserWindow::toggleDevTools() {
    auto *view = currentView();
    if (!view) {
        return;
    }
    if (!m_devToolsView) {
        m_devToolsView = new QWebEngineView();
        m_devToolsView->setAttribute(Qt::WA_DeleteOnClose, false);
        m_devToolsView->setWindowTitle("DevTools - Quanalv Browse");
        m_devToolsView->resize(1000, 700);
    }
    if (m_devToolsView->isVisible()) {
        m_devToolsView->hide();
        return;
    }
    view->page()->setDevToolsPage(m_devToolsView->page());
    m_devToolsView->show();
    m_devToolsView->raise();
}

void BrowserWindow::updateStarButton() {
    if (!m_starBtn) {
        return;
    }
    auto *view = currentView();
    const bool isNewTab = view && NewTabPage::isNewTabUrl(view->url());
    m_starBtn->setEnabled(!isNewTab);
    const bool saved = view && !isNewTab && m_bookmarks->isBookmarked(view->url());
    m_starBtn->setToolTip(saved ? "Remove bookmark" : "Bookmark this page");
    {
        QPixmap px(16, 16);
        px.fill(Qt::transparent);
        QPainter p(&px);
        p.setRenderHint(QPainter::Antialiasing);
        QPolygonF star;
        star << QPointF(8, 1.5) << QPointF(9.9, 5.6) << QPointF(14.5, 6.2)
             << QPointF(11.1, 9.3) << QPointF(12.0, 13.9) << QPointF(8, 11.7)
             << QPointF(4.0, 13.9) << QPointF(4.9, 9.3) << QPointF(1.5, 6.2)
             << QPointF(6.1, 5.6);
        const QColor strokeColor = isNewTab ? QColor("#9CA3AF") : (saved ? QColor("#2563EB") : QColor("#1F2937"));
        p.setPen(QPen(strokeColor, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(saved ? QBrush(QColor("#2563EB")) : QBrush(Qt::NoBrush));
        p.drawPolygon(star);
        m_starBtn->setIcon(QIcon(px));
    }
}

QWebEngineView *BrowserWindow::currentView() const {
    return m_tabs ? qobject_cast<QWebEngineView *>(m_tabs->currentWidget()) : nullptr;
}

QUrl BrowserWindow::normalizeInput(const QString &text) const {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return QUrl("https://www.google.com");
    }
    if (trimmed.startsWith("view-source:", Qt::CaseInsensitive)) {
        return QUrl(trimmed);
    }
    if (trimmed.contains("://")) {
        return QUrl::fromUserInput(trimmed);
    }
    if (!trimmed.contains(' ') && trimmed.contains('.')) {
        return QUrl::fromUserInput("https://" + trimmed);
    }
    QUrl search("https://www.google.com/search");
    QUrlQuery query;
    query.addQueryItem("q", trimmed);
    search.setQuery(query);
    return search;
}

namespace {
class HistoryPage : public QWebEnginePage {
public:
    HistoryPage(QWebEngineProfile *profile,
                std::function<void()> onClear,
                QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_onClear(std::move(onClear)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (url.scheme() == "qbrowse" && url.host() == "history" && url.path() == "/clear") {
            if (m_onClear) {
                m_onClear();
            }
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    std::function<void()> m_onClear;
};
} // namespace

void BrowserWindow::openHistoryPage() {
    if (!m_history || !m_tabs) {
        return;
    }

    auto renderHistory = [this](QWebEngineView *view) {
        const auto items = m_history->recent(500);
        QString rows;
        if (items.isEmpty()) {
            rows = "<div class='empty'>Your browsing history appears here.</div>";
        } else {
            for (const HistoryItem &item : items) {
                const QString safeTitle = item.title.toHtmlEscaped();
                const QString safeUrl = item.url.toString().toHtmlEscaped();
                const QString host = item.url.host().isEmpty()
                    ? QStringLiteral("Page")
                    : item.url.host().toHtmlEscaped();
                const QString badge = host.left(1).toUpper();
                rows += QString(
                    "<a class='row' href='%1' data-search='%3 %1'>"
                    "  <span class='badge'>%2</span>"
                    "  <span class='title'>%3</span>"
                    "  <span class='host'>%4</span>"
                    "</a>"
                ).arg(safeUrl, badge, safeTitle, host);
            }
        }

        const QString html = QString(
            "<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<title>History</title>"
            "<style>"
            "* { box-sizing: border-box; border-radius: 0px !important; }"
            "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
            "  background: #F5F7FB; color: #0F172A; "
            "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
            ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
            ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
            "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
            ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
            "  font-size: 18px; font-weight: 700; color: #0B192C; letter-spacing: -0.01em; }"
            ".search-wrap { flex: 1; padding: 0 24px; display: flex; align-items: center; }"
            "#filter { width: 100%; max-width: 680px; height: 36px; padding: 0 12px; "
            "  background: #F1F5F9; border: 1px solid #CBD5E1; color: #0F172A; "
            "  font-size: 13px; outline: none; }"
            "#filter:focus { background: #FFFFFF; border-color: #102542; }"
            ".body { display: flex; flex: 1; width: 100%; }"
            ".sidebar { width: 248px; flex-shrink: 0; background: #FFFFFF; "
            "  border-right: 1px solid #D8E0EA; padding: 12px 0; "
            "  display: flex; flex-direction: column; justify-content: space-between; }"
            ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
            "  color: #1E293B; font-size: 13px; font-weight: 600; "
            "  border-left: 3px solid transparent; }"
            ".nav-item:hover { background: #F1F5F9; }"
            ".nav-item.active { background: #EBF3FE; color: #102542; border-left-color: #102542; }"
            ".nav-danger { color: #991B1B; }"
            ".nav-danger:hover { background: #FEF2F2; }"
            ".side-note { padding: 14px 22px; border-top: 1px solid #E2E8F0; "
            "  font-size: 11px; color: #475569; line-height: 1.45; }"
            ".dot { display: inline-block; width: 7px; height: 7px; "
            "  background: #16A34A; margin-right: 6px; vertical-align: middle; }"
            ".main { flex: 1; min-width: 0; width: 100%; background: #FFFFFF; }"
            ".list-head { display: flex; justify-content: space-between; align-items: center; "
            "  padding: 12px 24px; background: #F8FAFC; border-bottom: 1px solid #E2E8F0; "
            "  font-size: 12px; font-weight: 600; color: #475569; text-transform: uppercase; "
            "  letter-spacing: 0.04em; }"
            ".row { display: flex; align-items: center; gap: 14px; width: 100%; "
            "  padding: 12px 24px; text-decoration: none; color: inherit; "
            "  border-bottom: 1px solid #EEF2F6; }"
            ".row:hover { background: #F1F5F9; }"
            ".badge { width: 24px; height: 24px; flex-shrink: 0; display: flex; "
            "  align-items: center; justify-content: center; background: #E2E8F0; "
            "  color: #0B192C; font-size: 11px; font-weight: 700; }"
            ".title { flex: 1; min-width: 0; font-size: 14px; font-weight: 500; "
            "  color: #0F172A; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
            ".host { flex-shrink: 0; max-width: 280px; font-size: 12px; color: #64748B; "
            "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
            ".empty { padding: 48px 24px; color: #64748B; font-size: 14px; }"
            "</style></head><body>"
            "<div class='app'>"
            "  <header class='topbar'>"
            "    <div class='brand'>History</div>"
            "    <div class='search-wrap'>"
            "      <input id='filter' type='search' placeholder='Search history'>"
            "    </div>"
            "  </header>"
            "  <div class='body'>"
            "    <aside class='sidebar'>"
            "      <nav>"
            "        <a class='nav-item active' href='#all'>Quanalv Browse history</a>"
            "        <a class='nav-item nav-danger' href='qbrowse://history/clear'>Delete browsing data</a>"
            "      </nav>"
            "    </aside>"
            "    <main class='main'>"
            "      <div class='list-head'><span>Visited pages</span><span id='count'>%1 item(s)</span></div>"
            "      <div id='rows'>%2</div>"
            "    </main>"
            "  </div>"
            "</div>"
            "<script>"
            "const input = document.getElementById('filter');"
            "const rows = Array.from(document.querySelectorAll('#rows .row'));"
            "const count = document.getElementById('count');"
            "if (input) {"
            "  input.addEventListener('input', () => {"
            "    const q = input.value.trim().toLowerCase();"
            "    let shown = 0;"
            "    for (const r of rows) {"
            "      const match = !q || (r.dataset.search || '').toLowerCase().includes(q);"
            "      r.style.display = match ? 'flex' : 'none';"
            "      if (match) shown++;"
            "    }"
            "    count.textContent = shown + ' item(s)';"
            "  });"
            "}"
            "</script></body></html>"
        ).arg(items.size()).arg(rows);

        view->setHtml(themeQbrowseHtml(html), QUrl("qbrowse://history"));
    };

    auto *view = new QWebEngineView(this);
    auto *page = new HistoryPage(
        m_profile,
        [this, view, renderHistory]() {
            const auto choice = QMessageBox::question(
                this,
                "Clear Browsing History",
                "Are you sure you want to permanently remove all saved history from this device?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No
            );
            if (choice == QMessageBox::Yes) {
                m_history->clear();
                renderHistory(view);
            }
        },
        view
    );
    view->setPage(page);
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }

    const int tabIdx = m_tabs->addTab(view, "History");
    m_tabs->setCurrentIndex(tabIdx);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int idx = m_tabs->indexOf(view);
        if (idx >= 0) {
            m_tabs->setTabText(idx, title.isEmpty() ? "History" : title.left(24));
        }
        if (view == currentView()) {
            setWindowTitle((title.isEmpty() ? "History" : title) + " - Quanalv Browse");
        }
    });

    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            m_addressBar->setText(changedUrl.toString());
            updateStarButton();
        }
    });

    connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok) {
        if (ok && m_history) {
            m_history->record(view->title(), view->url());
        }
    });

    renderHistory(view);
}

namespace {
class DownloadsPage : public QWebEnginePage {
public:
    DownloadsPage(QWebEngineProfile *profile,
                  DownloadManager *manager,
                  QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_manager(manager) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (m_manager && url.scheme() == "qbrowse" && url.host() == "downloads") {
            const QString path = url.path();
            const QUrlQuery q(url);
            if (path == "/clear") {
                m_manager->clearCompleted();
                return false;
            }
            if (path == "/open-folder") {
                m_manager->openDownloadsFolder();
                return false;
            }
            if (path == "/pause") {
                m_manager->togglePauseById(q.queryItemValue("id").toLongLong());
                return false;
            }
            if (path == "/cancel") {
                m_manager->cancelById(q.queryItemValue("id").toLongLong());
                return false;
            }
            if (path == "/open") {
                m_manager->openFileById(q.queryItemValue("id").toLongLong());
                return false;
            }
            if (path == "/folder") {
                m_manager->openFolderById(q.queryItemValue("id").toLongLong());
                return false;
            }
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    DownloadManager *m_manager = nullptr;
};
} // namespace

void BrowserWindow::openDownloadsPage() {
    if (!m_downloads || !m_tabs) {
        return;
    }

    auto *view = new QWebEngineView(this);
    auto *page = new DownloadsPage(m_profile, m_downloads, view);
    view->setPage(page);
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }

    const int tabIdx = m_tabs->addTab(view, "Downloads");
    m_tabs->setCurrentIndex(tabIdx);

    auto refreshView = [this, view]() {
        const QString html = m_downloadStore
            ? m_downloadStore->renderFullPageHtml()
            : m_downloads->renderPageHtml();
        view->setHtml(themeQbrowseHtml(html), QUrl("qbrowse://downloads"));
    };

    connect(m_downloads, &DownloadManager::downloadsChanged, view, refreshView);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int idx = m_tabs->indexOf(view);
        if (idx >= 0) {
            m_tabs->setTabText(idx, title.isEmpty() ? "Downloads" : title.left(24));
        }
        if (view == currentView()) {
            setWindowTitle((title.isEmpty() ? "Downloads" : title) + " - Quanalv Browse");
        }
    });

    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            m_addressBar->setText(changedUrl.toString());
            updateStarButton();
        }
    });

    refreshView();
}
namespace {
class SettingsSavePage : public QWebEnginePage {
public:
    SettingsSavePage(QWebEngineProfile *profile,
                     std::function<void(const QUrl &)> onSave,
                     QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_onSave(std::move(onSave)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (url.scheme() == "qbrowse" && url.host() == "settings" && url.path() == "/save") {
            if (m_onSave) { m_onSave(url); }
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    std::function<void(const QUrl &)> m_onSave;
};
} // namespace

void BrowserWindow::openSettingsPage() {
    if (!m_tabs) { return; }
    auto *view = new QWebEngineView(this);
    auto *page = new SettingsSavePage(
        m_profile,
        [this, view](const QUrl &url) {
            if (url.path() == "/import-dict") {
                const QString imported = SpellCheckManager::importDictionary(this);
                BrowserSettings s = SettingsPage::load();
                if (!imported.isEmpty()) {
                    s.spellCheckEnabled = true;
                    s.spellCheckLanguage = imported;
                    SettingsPage::save(s);
                    SpellCheckManager::apply(m_profile, s.spellCheckEnabled, s.spellCheckLanguage);
                }
                view->setHtml(themeQbrowseHtml(SettingsPage::html(s, !imported.isEmpty())), QUrl("qbrowse://settings"));
                return;
            }
            QUrlQuery q(url);
            BrowserSettings s = SettingsPage::load();
            s.searchEngine = q.queryItemValue("engine");
            s.startupUrl = q.queryItemValue("startup");
            s.showBookmarksBar = q.hasQueryItem("bookmarks");
            s.restoreSession = q.hasQueryItem("restore");
            if (!s.restoreSession) { SessionStore::clear(); }
            s.language = q.queryItemValue("lang") == "es" ? "es" : "en";
            s.theme = Theme::modeToString(Theme::parseMode(q.queryItemValue("theme")));
            SettingsPage::save(s);
            applyTheme(s.theme, view);
            s.spellCheckEnabled = q.hasQueryItem("spellcheck");
            const QString spellLang = q.queryItemValue("spelllang").trimmed();
            if (!spellLang.isEmpty()) {
                s.spellCheckLanguage = spellLang;
            }
            SettingsPage::save(s);
            SpellCheckManager::apply(m_profile, s.spellCheckEnabled, s.spellCheckLanguage);
            if (m_bookmarksBar) { m_bookmarksBar->setVisible(s.showBookmarksBar); }
            view->setHtml(themeQbrowseHtml(SettingsPage::html(s, true)), QUrl("qbrowse://settings"));
        },
        view
    );
    view->setPage(page);
    page->settings()->setAttribute(QWebEngineSettings::ForceDarkMode, false);
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }
    const int tabIdx = m_tabs->addTab(view, "Settings");
    m_tabs->setCurrentIndex(tabIdx);
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) { m_addressBar->setText(changedUrl.toString()); }
    });
    view->setHtml(themeQbrowseHtml(SettingsPage::html(SettingsPage::load(), false)), QUrl("qbrowse://settings"));
}
void BrowserWindow::applyThemeToView(QWebEngineView *view, bool dark, QWebEngineView *skipSettingsView) {
    if (!view || !view->page()) {
        return;
    }
    view->page()->setBackgroundColor(dark ? QColor("#0B192C") : QColor("#FFFFFF"));
    const QUrl u = view->url();
    const bool isNewTab = NewTabPage::isNewTabUrl(u);
    const bool isSettings = (u.scheme() == "qbrowse" && u.host() == "settings");
    view->page()->settings()->setAttribute(
        QWebEngineSettings::ForceDarkMode, dark && !isNewTab && !isSettings);

    if (isNewTab) {
        view->page()->runJavaScript(dark
            ? QStringLiteral("document.documentElement.setAttribute('data-theme','dark');")
            : QStringLiteral("document.documentElement.setAttribute('data-theme','light');"));
    } else if (isSettings && view != skipSettingsView) {
        view->setHtml(themeQbrowseHtml(SettingsPage::html(SettingsPage::load(), false)), QUrl("qbrowse://settings"));
    }
}

void BrowserWindow::applyTheme(const QString &themeKey, QWebEngineView *skipSettingsView) {
    if (m_applyingTheme) {
        return;
    }
    m_applyingTheme = true;
    const Theme::Mode mode = Theme::parseMode(themeKey);
    Theme::syncColorScheme(mode);
    const bool dark = Theme::isDarkActive(mode);
    if (m_profile && m_profile->settings()) {
        m_profile->settings()->setAttribute(QWebEngineSettings::ForceDarkMode, dark);
    }
    Theme::applyChrome(m_chrome, mode);
    if (m_tabs) {
        for (int i = 0; i < m_tabs->count(); ++i) {
            if (auto *v = qobject_cast<QWebEngineView *>(m_tabs->widget(i))) {
                applyThemeToView(v, dark, skipSettingsView);
            }
        }
    }
    m_applyingTheme = false;
}

void BrowserWindow::closeEvent(QCloseEvent *event) {
    if (!m_incognito && m_tabs) {
        if (!m_incognito && SettingsPage::load().restoreSession) {
            QList<QUrl> urls;
            for (int i = 0; i < m_tabs->count(); ++i) {
                if (auto *v = qobject_cast<QWebEngineView *>(m_tabs->widget(i))) {
                    urls.push_back(v->url());
                }
            }
            SessionStore::save(urls, m_tabs->currentIndex());
        } else {
            SessionStore::clear();
        }
    }
    QMainWindow::closeEvent(event);
}

namespace {
class BookmarksWebPage : public QWebEnginePage {
public:
    BookmarksWebPage(QWebEngineProfile *profile,
                     std::function<void(const QUrl &)> onAction,
                     QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_onAction(std::move(onAction)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (url.scheme() == "qbrowse" && url.host() == "bookmarks" && url.path() != "/") {
            if (m_onAction) { m_onAction(url); }
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    std::function<void(const QUrl &)> m_onAction;
};

class CookiesWebPage : public QWebEnginePage {
public:
    CookiesWebPage(QWebEngineProfile *profile,
                   std::function<void(const QUrl &)> onAction,
                   QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_onAction(std::move(onAction)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (url.scheme() == "qbrowse" && url.host() == "cookies" && url.path() != "/") {
            if (m_onAction) { m_onAction(url); }
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    std::function<void(const QUrl &)> m_onAction;
};
} // namespace

void BrowserWindow::openBookmarksPage() {
    if (!m_tabs || !m_bookmarks) { return; }
    auto *view = new QWebEngineView(this);
    auto *page = new BookmarksWebPage(
        m_profile,
        [this, view](const QUrl &url) {
            if (url.path() == "/delete") {
                QUrlQuery q(url);
                const QUrl target(QUrl::fromPercentEncoding(q.queryItemValue("url").toUtf8()));
                if (m_bookmarks->isBookmarked(target)) {
                    m_bookmarks->toggle(QString(), target);
                }
                view->setHtml(BookmarksPage::html(m_bookmarks->all(), "Bookmark removed."), QUrl("qbrowse://bookmarks"));
                return;
            }
            if (url.path() == "/import") {
                const QString path = QFileDialog::getOpenFileName(
                    this, "Import Bookmarks HTML", QString(), "HTML Files (*.html *.htm)"
                );
                if (!path.isEmpty()) {
                    QFile f(path);
                    if (f.open(QIODevice::ReadOnly)) {
                        const auto items = BookmarksPage::parseNetscapeHtml(QString::fromUtf8(f.readAll()));
                        int added = 0;
                        for (const BookmarkItem &it : items) {
                            if (!m_bookmarks->isBookmarked(it.url)) {
                                m_bookmarks->toggle(it.title, it.url);
                                added++;
                            }
                        }
                        view->setHtml(
                            BookmarksPage::html(m_bookmarks->all(), QString("Imported %1 bookmark(s).").arg(added)),
                            QUrl("qbrowse://bookmarks")
                        );
                    }
                }
                return;
            }
            if (url.path() == "/export") {
                const QString path = QFileDialog::getSaveFileName(
                    this, "Export Bookmarks HTML", "quanalv-bookmarks.html", "HTML Files (*.html)"
                );
                if (!path.isEmpty()) {
                    QFile f(path);
                    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                        f.write(BookmarksPage::exportNetscapeHtml(m_bookmarks->all()).toUtf8());
                        view->setHtml(
                            BookmarksPage::html(m_bookmarks->all(), "Bookmarks exported."),
                            QUrl("qbrowse://bookmarks")
                        );
                    }
                }
            }
        },
        view
    );
    view->setPage(page);
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }
    const int tabIdx = m_tabs->addTab(view, "Bookmarks");
    m_tabs->setCurrentIndex(tabIdx);
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) { m_addressBar->setText(changedUrl.toString()); }
    });
    view->setHtml(BookmarksPage::html(m_bookmarks->all()), QUrl("qbrowse://bookmarks"));
}

void BrowserWindow::openCookiesPage() {
    if (!m_tabs || !m_cookies) { return; }
    auto *view = new QWebEngineView(this);
    auto *page = new CookiesWebPage(
        m_profile,
        [this, view](const QUrl &url) {
            if (url.path() == "/delete") {
                QUrlQuery q(url);
                const QString dom = QUrl::fromPercentEncoding(q.queryItemValue("domain").toUtf8());
                m_cookies->deleteDomain(dom);
                view->setHtml(
                    CookieManager::html(m_cookies->domains(), QString("Removed cookies for %1.").arg(dom)),
                    QUrl("qbrowse://cookies")
                );
                return;
            }
            if (url.path() == "/clear") {
                const auto choice = QMessageBox::question(
                    this,
                    "Clear Cookies & Cache",
                    "Are you sure you want to delete all cookies and cached site data?",
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No
                );
                if (choice == QMessageBox::Yes) {
                    m_cookies->clearAll();
                    view->setHtml(
                        CookieManager::html(m_cookies->domains(), "All cookies and cache cleared."),
                        QUrl("qbrowse://cookies")
                    );
                }
            }
        },
        view
    );
    view->setPage(page);
    if (m_fullscreen) {
        m_fullscreen->attachView(view);
    }
    const int tabIdx = m_tabs->addTab(view, "Cookies & Data");
    m_tabs->setCurrentIndex(tabIdx);
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) { m_addressBar->setText(changedUrl.toString()); }
    });
    view->setHtml(CookieManager::html(m_cookies->domains()), QUrl("qbrowse://cookies"));
}

namespace {
class UpdatesWebPage : public QWebEnginePage {
public:
    UpdatesWebPage(QWebEngineProfile *profile,
                   std::function<void(const QUrl &)> onAction,
                   QObject *parent = nullptr)
        : QWebEnginePage(profile, parent), m_onAction(std::move(onAction)) {}

protected:
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override {
        if (url.scheme() == "qbrowse" && url.host() == "updates" && url.path() != "/") {
            if (m_onAction) { m_onAction(url); }
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }

private:
    std::function<void(const QUrl &)> m_onAction;
};
} // namespace

void BrowserWindow::openUpdatesPage() {
    if (!m_tabs) { return; }
    auto *view = new QWebEngineView(this);
    auto *page = new UpdatesWebPage(
        m_profile,
        [this, view](const QUrl &url) {
            if (url.path() == "/check") {
                view->setHtml(themeQbrowseHtml(UpdatesPage::html(UpdatesPage::check(), "Checked origin/main.")), QUrl("qbrowse://updates"));
                return;
            }
            if (url.path() == "/install") {
                const UpdateStatus status = UpdatesPage::check();
                QString err;
                                {
                    QSettings store;
                    store.setValue("updates/updatedFrom", status.localCommit);
                    store.sync();
                }
                                {
                    QSettings store;
                    store.setValue("updates/updatedFrom", status.localCommit);
                    store.sync();
                }
                if (UpdatesPage::launchSelfUpdate(status.repoPath, &err)) {
                    view->setHtml(themeQbrowseHtml(UpdatesPage::html(status, "Updater started — closing to rebuild and relaunch...")), QUrl("qbrowse://updates"));
                    QTimer::singleShot(400, this, []() { QCoreApplication::quit(); });
                } else {
                    view->setHtml(themeQbrowseHtml(UpdatesPage::html(status, err)), QUrl("qbrowse://updates"));
                }
            }
        },
        view
    );
    view->setPage(page);
    const int tabIdx = m_tabs->addTab(view, "Updates");
    m_tabs->setCurrentIndex(tabIdx);
    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) { m_addressBar->setText(changedUrl.toString()); }
    });
    view->setHtml(themeQbrowseHtml(UpdatesPage::html(UpdatesPage::check())), QUrl("qbrowse://updates"));
}

void BrowserWindow::openPasswordsPage() {
    if (!m_passwords || !m_tabs) {
        return;
    }

    auto *view = new QWebEngineView(this);
    auto refreshView = [this, view]() {
        view->setHtml(m_passwords->renderPageHtml(), QUrl("qbrowse://passwords"));
    };

    QWebEnginePage *page = m_passwords->createManagementPage(m_profile, this, refreshView, view);
    view->setPage(page);

    const int tabIdx = m_tabs->addTab(view, "Passwords");
    m_tabs->setCurrentIndex(tabIdx);

    connect(view, &QWebEngineView::urlChanged, this, [this, view](const QUrl &changedUrl) {
        if (view == currentView()) {
            m_addressBar->setText(changedUrl.toString());
            updateStarButton();
        }
    });

    refreshView();
}