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

protected:
    QWebEnginePage *createWindow(WebWindowType type) override;

private:
    std::function<QWebEnginePage *(bool switchToTab)> m_createTabPage;
};