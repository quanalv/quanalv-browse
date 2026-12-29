#pragma once

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QSqlDatabase>
#include <QString>
#include <QVector>
#include <functional>

class QEvent;
class QToolButton;
class QWebEnginePage;
class QWebEngineProfile;
class QWebEngineView;
class QWidget;

struct PasswordEntry {
    qint64 id = 0;
    QString origin;
    QString username;
};

// Portable SQLite-backed encrypted password store using QStandardPaths
// and Qt 6 QCryptographicHash (SHA-256 stream + integrity tag), with
// a Light Mode 0px qbrowse://passwords management page.
class PasswordStore : public QObject {
    Q_OBJECT

public:
    explicit PasswordStore(bool incognito = false, QObject *parent = nullptr);
    ~PasswordStore() override;

    bool isIncognito() const { return m_incognito; }
    bool saveCredential(const QString &origin,
                        const QString &username,
                        const QString &password);
    bool hasExactCredential(const QString &origin,
                            const QString &username,
                            const QString &password) const;
    QVector<PasswordEntry> listEntries() const;
    QString revealPassword(qint64 id) const;
    bool removeEntry(qint64 id);
    void clearAll();

    void attachView(QWebEngineView *view, QWidget *promptHost);
    QString renderPageHtml() const;
    QWebEnginePage *createManagementPage(QWebEngineProfile *profile,
                                         QWidget *dialogParent,
                                         std::function<void()> onRefresh,
                                         QObject *parent = nullptr);
    QToolButton *createToolbarButton(QWidget *parent,
                                     std::function<void()> onOpen) const;

signals:
    void passwordsChanged();

private:
    QByteArray loadOrCreateKey(const QString &dataDir);
    QByteArray encryptSecret(const QString &plainText) const;
    QString decryptSecret(const QByteArray &blob, bool *ok = nullptr) const;
    static QByteArray keystream(const QByteArray &key, const QByteArray &nonce, int length);
    static QByteArray computeTag(const QByteArray &key,
                                 const QByteArray &nonce,
                                 const QByteArray &cipher);
    static QString normalizeOrigin(const QString &raw);
    void installFormObserver(QWebEngineView *view);
    void probePendingLogin(QWebEngineView *view, QWidget *promptHost);
    void showSavePrompt(QWidget *promptHost,
                        const QString &origin,
                        const QString &username,
                        const QString &password);

    bool m_incognito = false;
    QSqlDatabase m_db;
    QString m_connectionName;
    QByteArray m_key;
    QPointer<QWidget> m_activePromptBar;
};
