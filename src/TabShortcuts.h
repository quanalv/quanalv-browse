#pragma once

#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QVector>
#include <functional>

class QEvent;
class QLineEdit;
class QTabWidget;
class QWidget;

// Keyboard shortcuts (Ctrl+T, Ctrl+W, Ctrl+Shift+T, Ctrl+L, Ctrl+Tab,
// Ctrl+Shift+Tab), closed-tab reopen stack, and right-click tab context menu.
class TabShortcuts : public QObject {
    Q_OBJECT

public:
    using OpenTabFn = std::function<void(const QUrl &)>;
    using CloseTabFn = std::function<void(int)>;

    TabShortcuts(QWidget *host,
                 QTabWidget *tabs,
                 QLineEdit *addressBar,
                 OpenTabFn openTab,
                 CloseTabFn closeTab,
                 QObject *parent = nullptr);
    ~TabShortcuts() override;

    void recordClosedTab(const QUrl &url);
    void reopenLastClosedTab();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showTabContextMenu(const QPoint &pos);
    void switchTabByOffset(int delta);

    QPointer<QWidget> m_host;
    QPointer<QTabWidget> m_tabs;
    QPointer<QLineEdit> m_addressBar;
    OpenTabFn m_openTab;
    CloseTabFn m_closeTab;
    QVector<QUrl> m_closedStack;

    static constexpr int kMaxClosedTabs = 50;
};
