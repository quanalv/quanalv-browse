#include "TabWebPage.h"

#include <QSettings>

TabWebPage::TabWebPage(QWebEngineProfile *profile,
                       std::function<QWebEnginePage *(bool switchToTab)> createTabPage,
                       QObject *parent)
    : QWebEnginePage(profile, parent), m_createTabPage(std::move(createTabPage)) {}

bool TabWebPage::blockPopupsEnabled() {
    return QSettings().value("privacy/blockPopups", true).toBool();
}

void TabWebPage::setBlockPopupsEnabled(bool enabled) {
    QSettings store;
    store.setValue("privacy/blockPopups", enabled);
    store.sync();
}

void TabWebPage::setNavigationInterceptor(std::function<bool(const QUrl &)> interceptor) {
    m_navInterceptor = std::move(interceptor);
}

QWebEnginePage *TabWebPage::createWindow(WebWindowType type) {
    if (!m_createTabPage) {
        return nullptr;
    }
    if (type != QWebEnginePage::WebBrowserTab && type != QWebEnginePage::WebBrowserBackgroundTab && blockPopupsEnabled()) {
        return nullptr;
    }
    const bool switchToTab = (type != QWebEnginePage::WebBrowserBackgroundTab);
    return m_createTabPage(switchToTab);
}

bool TabWebPage::acceptNavigationRequest(const QUrl &url,
                                         NavigationType type,
                                         bool isMainFrame) {
    if (m_navInterceptor && m_navInterceptor(url)) {
        return false;
    }
    return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
}