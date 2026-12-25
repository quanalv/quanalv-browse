#include "BrowserWindow.h"

#include <QDir>
#include <QStandardPaths>
#include <QToolBar>
#include <QToolButton>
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

    auto *toolbar = addToolBar("Navigation");
    toolbar->setMovable(false);
    toolbar->setStyleSheet(
        "QToolBar { background: #0B192C; spacing: 6px; padding: 6px; border: none; }"
        "QToolButton { color: #FFFFFF; background: transparent; padding: 4px 8px; border-radius: 4px; }"
        "QToolButton:hover { background: #1E3A5F; }"
        "QLineEdit { background: #102542; color: #FFFFFF; border: 1px solid #2A4D7A; "
        "border-radius: 4px; padding: 5px 8px; }"
    );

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

    auto *newTabBtn = new QToolButton(this);
    newTabBtn->setText("+");
    connect(newTabBtn, &QToolButton::clicked, this, [this]() {
        addNewTab();
    });

    toolbar->addWidget(backBtn);
    toolbar->addWidget(forwardBtn);
    toolbar->addWidget(reloadBtn);
    toolbar->addWidget(m_addressBar);
    toolbar->addWidget(newTabBtn);

    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setDocumentMode(true);
    setCentralWidget(m_tabs);

    connect(m_tabs, &QTabWidget::tabCloseRequested,
            this, &BrowserWindow::closeTab);
    connect(m_tabs, &QTabWidget::currentChanged,
            this, &BrowserWindow::syncToolbarWithCurrentTab);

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
            m_addressBar->setText(changedUrl.toString());
        }
    });

    view->setUrl(url);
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
        m_addressBar->setText(view->url().toString());
        const QString title = view->title();
        setWindowTitle(title.isEmpty() ? "Quanalv Browse" : title + " - Quanalv Browse");
    }
}

QWebEngineView *BrowserWindow::currentView() const {
    return qobject_cast<QWebEngineView *>(m_tabs->currentWidget());
}

QUrl BrowserWindow::normalizeInput(const QString &text) const {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return QUrl("https://duckduckgo.com");
    }
    if (trimmed.contains("://")) {
        return QUrl::fromUserInput(trimmed);
    }
    if (!trimmed.contains(' ') && trimmed.contains('.')) {
        return QUrl::fromUserInput("https://" + trimmed);
    }
    QUrl search("https://duckduckgo.com");
    QUrlQuery query;
    query.addQueryItem("q", trimmed);
    search.setQuery(query);
    return search;
}
