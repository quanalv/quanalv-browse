#pragma once

#include <QWebEnginePage>
#include <functional>

class TabWebPage : public QWebEnginePage {
    Q_OBJECT

public:
    TabWebPage(QWebEngineProfile *profile,
               std::function<QWebEnginePage *(bool switchToTab)> createTabPage,
               QObject *parent = nullptr);

    static bool blockPopupsEnabled();
    static void setBlockPopupsEnabled(bool enabled);

    void setNavigationInterceptor(std::function<bool(const QUrl &)> interceptor);

protected:
    QWebEnginePage *createWindow(WebWindowType type) override;
    bool acceptNavigationRequest(const QUrl &url,
                                 NavigationType type,
                                 bool isMainFrame) override;

private:
    std::function<QWebEnginePage *(bool switchToTab)> m_createTabPage;
    std::function<bool(const QUrl &)> m_navInterceptor;
};