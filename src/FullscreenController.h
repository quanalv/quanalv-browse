#pragma once

#include <QObject>
#include <QPointer>
#include <QVector>

class QEvent;
class QWebEngineProfile;
class QWebEngineView;
class QWidget;

// Handles HTML5 fullscreen video requests (QWebEnginePage::fullScreenRequested),
// hides browser chrome while in fullscreen, and exits cleanly on Esc.
class FullscreenController : public QObject {
    Q_OBJECT

public:
    FullscreenController(QWidget *window,
                         QWebEngineProfile *profile,
                         QVector<QWidget *> chromeWidgets,
                         QObject *parent = nullptr);
    ~FullscreenController() override;

    void attachView(QWebEngineView *view);
    bool isFullscreen() const { return m_isFullscreen; }
    void exitFullscreen();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct ChromeEntry {
        QPointer<QWidget> widget;
        bool wasVisible = true;
    };

    void enterFullscreen(QWebEngineView *view);
    void restoreChrome();

    QPointer<QWidget> m_window;
    QPointer<QWebEngineView> m_fullscreenView;
    QVector<ChromeEntry> m_chrome;
    bool m_isFullscreen = false;
    bool m_wasMaximized = false;
};
