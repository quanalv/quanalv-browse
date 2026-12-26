#pragma once

#include <QPointer>
#include <QWebEngineView>
#include <QWidget>
#include <functional>

class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;

// Toggleable bottom Find-in-Page bar (Ctrl+F, Previous, Next, Close, Esc)
// and Page Zoom shortcuts (Ctrl+=/+, Ctrl+-, Ctrl+0 clamped to 0.25..3.0).
class FindBar : public QWidget {
    Q_OBJECT

public:
    using ViewProvider = std::function<QWebEngineView *()>;

    explicit FindBar(ViewProvider viewProvider, QWidget *parent = nullptr);

    void openAndFocus();
    void closeAndClear();
    void onActiveViewChanged();

    static void installShortcuts(QWidget *host, FindBar *findBar, ViewProvider viewProvider);
    static qreal adjustZoom(QWebEngineView *view, qreal delta);
    static void resetZoom(QWebEngineView *view);

    static constexpr qreal kMinZoom = 0.25;
    static constexpr qreal kMaxZoom = 3.0;
    static constexpr qreal kZoomStep = 0.1;

private:
    void runFind(bool backward);
    void clearHighlights(QWebEngineView *view);
    void showZoomIndicator(QWidget *host, int deltaPercent, int currentPercent, bool isReset);

    ViewProvider m_viewProvider;
    QPointer<QWebEngineView> m_lastView;
    QLineEdit *m_input = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
    QPointer<QLabel> m_zoomToast;
    QTimer *m_zoomHideTimer = nullptr;
};
