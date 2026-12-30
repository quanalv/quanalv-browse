#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

class QEvent;
class QLabel;
class QTimer;
class QWebEnginePage;
class QWebEngineView;
class QWidget;

// Handles Ctrl+P / printRequested (export to PDF via page->printToPdf),
// Ctrl+S (save page via CompleteHtmlSaveFormat), and a brief status toast.
class PrintHelper : public QObject {
    Q_OBJECT

public:
    using ViewProvider = std::function<QWebEngineView *()>;

    PrintHelper(QWidget *host, ViewProvider viewProvider, QObject *parent = nullptr);
    ~PrintHelper() override;

    void attachPage(QWebEnginePage *page);
    void exportCurrentToPdf();
    void saveCurrentAsHtml();

    static QString sanitizeFileName(const QString &rawTitle);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void exportPageToPdf(QWebEnginePage *page);
    void savePageAsHtml(QWebEnginePage *page);
    void showStatusToast(const QString &message, bool isError = false);
    static QString defaultSaveDirectory();

    QPointer<QWidget> m_host;
    ViewProvider m_viewProvider;
    QPointer<QLabel> m_toast;
    QTimer *m_toastTimer = nullptr;
};
