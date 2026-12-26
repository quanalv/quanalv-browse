#pragma once

#include <QList>
#include <QNetworkCookie>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

class QWebEngineCookieStore;
class QWebEngineProfile;

class CookieManager : public QObject {
    Q_OBJECT

public:
    explicit CookieManager(QWebEngineProfile *profile,
                           bool incognito = false,
                           QObject *parent = nullptr);

    QStringList domains() const;
    void deleteDomain(const QString &domain);
    void clearAll();
    static QString html(const QStringList &domains, const QString &notice = QString());

private:
    static QString normalizeDomain(const QString &raw);

    QWebEngineProfile *m_profile = nullptr;
    QWebEngineCookieStore *m_store = nullptr;
    bool m_incognito = false;
    QList<QNetworkCookie> m_cookies;
    QSet<QString> m_domains;
};