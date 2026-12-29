#pragma once

#include <QObject>
#include <QPointer>
#include <QSet>

class QEvent;
class QTabWidget;
class QWidget;

// Enables drag-and-drop tab reordering (QTabBar::setMovable) and
// Pin/Unpin Tab support (left-grouped, compact, close-protected tabs).
class TabPinManager : public QObject {
    Q_OBJECT

public:
    explicit TabPinManager(QTabWidget *tabs, QObject *parent = nullptr);

    bool isPinned(int index) const;
    bool isPinnedWidget(QWidget *widget) const;
    void setPinned(int index, bool pinned);
    void togglePinned(int index);
    void applyTitleForWidget(QWidget *widget, const QString &fullTitle);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    int pinnedCount() const;
    void enforcePinnedOrder();
    void updateTabAppearance(int index);
    void showPinContextMenu(const QPoint &pos);

    QPointer<QTabWidget> m_tabs;
    QSet<QWidget *> m_pinned;
    bool m_reordering = false;
};
