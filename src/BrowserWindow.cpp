#include "BrowserWindow.h"
#include "BookmarkStore.h"
#include "NewTabPage.h"
#include "Theme.h"

#include <QDir>
#include <QKeySequence>
#include <QShortcut>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QWebEnginePage>

BrowserWindow::BrowserWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Quanalv Browse");

    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir + "/profile");
    QDir().mkpath(dataDir + "/cache");

    m_profile = new QWebEngineProfile("QuanalvDefault", this);
    m_profile->setPersistentStoragePath(dataDir + "/profile");
    m_profile->setCachePath(dataDir + "/cache");
    m_profile->setPersistentCookiesPolicy(
        QWebEngineProfile::ForcePersistentCookies);

    m_bookmarks = new BookmarkStore(this);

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
    m_starBtn->setText("Star");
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
    toolbar->addWidget(m_starBtn);
    toolbar->addWidget(newTabBtn);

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
    m_tabs->setStyleSheet(Theme::tabWidgetStyleSheet());
    setCentralWidget(m_tabs);

    connect(m_tabs, &QTabWidget::tabCloseRequested,
            this, &BrowserWindow::closeTab);
    connect(m_tabs, &QTabWidget::currentChanged,
            this, &BrowserWindow::syncToolbarWithCurrentTab);

    new QShortcut(QKeySequence(Qt::Key_F12), this, [this]() {
        toggleDevTools();
    });

    addNewTab();
}

void BrowserWindow::addNewTab(const QUrl &url) {
    auto *view = new QWebEngineView(this);
    auto *page = new QWebEnginePage(m_profile, view);
    view->setPage(page);

    const int index = m_tabs->addTab(view, "New Tab");
    m_tabs->setCurrentIndex(index);

    connect(view, &QWebEngineView::titleChanged, this, [this, view](const QString &title) {
        const int idx = m_tabs->indexOf(view);
        if (idx >= 0) {
            m_tabs->setTabText(idx, title.isEmpty() ? "New Tab" : title.left(24));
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

    view->setUrl(url.isEmpty() ? NewTabPage::url() : url);
}

void BrowserWindow::closeTab(int index) {
    if (m_tabs->count() <= 1) {
        close();
        return;
    }
    QWidget *widget = m_tabs->widget(index);
    m_tabs->removeTab(index);
    delete widget;
}

void BrowserWindow::navigateFromAddressBar() {
    if (auto *view = currentView()) {
        view->setUrl(normalizeInput(m_addressBar->text()));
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
    m_starBtn->setText(saved ? "Starred" : "Star");
}

QWebEngineView *BrowserWindow::currentView() const {
    return m_tabs ? qobject_cast<QWebEngineView *>(m_tabs->currentWidget()) : nullptr;
}

QUrl BrowserWindow::normalizeInput(const QString &text) const {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return QUrl("https://www.google.com");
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
