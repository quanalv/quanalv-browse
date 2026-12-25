#pragma once

#include <QMainWindow>
#include <QLineEdit>
#include <QTabWidget>
#include <QWebEngineProfile>
#include <QWebEngineView>

class BrowserWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit BrowserWindow(QWidget *parent = nullptr);

private slots:
    void addNewTab(const QUrl &url = QUrl("https://duckduckgo.com"));
    void closeTab(int index);
    void navigateFromAddressBar();
    void syncToolbarWithCurrentTab();

private:
    QWebEngineView *currentView() const;
    QUrl normalizeInput(const QString &text) const;

    QWebEngineProfile *m_profile = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLineEdit *m_addressBar = nullptr;
};
