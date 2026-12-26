#include "CookieManager.h"

#include <QWebEngineCookieStore>
#include <QWebEngineProfile>
#include <QUrl>
#include <algorithm>

CookieManager::CookieManager(QWebEngineProfile *profile,
                             bool incognito,
                             QObject *parent)
    : QObject(parent),
      m_profile(profile),
      m_store(profile ? profile->cookieStore() : nullptr),
      m_incognito(incognito) {
    if (!m_store) {
        return;
    }

    connect(m_store, &QWebEngineCookieStore::cookieAdded, this,
            [this](const QNetworkCookie &cookie) {
        const QString dom = normalizeDomain(cookie.domain());
        if (!dom.isEmpty()) {
            m_domains.insert(dom);
        }
        for (int i = 0; i < m_cookies.size(); ++i) {
            if (m_cookies[i].name() == cookie.name() &&
                m_cookies[i].domain() == cookie.domain() &&
                m_cookies[i].path() == cookie.path()) {
                m_cookies[i] = cookie;
                return;
            }
        }
        m_cookies.push_back(cookie);
    });

    connect(m_store, &QWebEngineCookieStore::cookieRemoved, this,
            [this](const QNetworkCookie &cookie) {
        for (int i = m_cookies.size() - 1; i >= 0; --i) {
            if (m_cookies[i].name() == cookie.name() &&
                m_cookies[i].domain() == cookie.domain() &&
                m_cookies[i].path() == cookie.path()) {
                m_cookies.removeAt(i);
            }
        }
    });

    if (!m_incognito) {
        m_store->loadAllCookies();
    }
}

QString CookieManager::normalizeDomain(const QString &raw) {
    QString clean = raw.trimmed().toLower();
    while (clean.startsWith('.')) {
        clean.remove(0, 1);
    }
    return clean;
}

QStringList CookieManager::domains() const {
    QStringList list = m_domains.values();
    std::sort(list.begin(), list.end());
    return list;
}

void CookieManager::deleteDomain(const QString &domain) {
    const QString target = normalizeDomain(domain);
    if (!m_store || target.isEmpty()) {
        return;
    }
    const QList<QNetworkCookie> snapshot = m_cookies;
    for (const QNetworkCookie &cookie : snapshot) {
        if (normalizeDomain(cookie.domain()) == target) {
            m_store->deleteCookie(cookie);
        }
    }
    m_domains.remove(target);
}

void CookieManager::clearAll() {
    if (m_store) {
        m_store->deleteAllCookies();
    }
    if (m_profile) {
        m_profile->clearHttpCache();
    }
    m_cookies.clear();
    m_domains.clear();
}

QString CookieManager::html(const QStringList &domains, const QString &notice) {
    QString rows;
    if (domains.isEmpty()) {
        rows = "<div class='empty'>No cookie domains recorded in this session yet.</div>";
    } else {
        for (const QString &dom : domains) {
            const QString safe = dom.toHtmlEscaped();
            const QString enc = QString::fromUtf8(QUrl::toPercentEncoding(dom));
            rows += QString(
                "<div class='row' data-search='%1'>"
                "  <span class='badge'>%2</span>"
                "  <span class='title'>%1</span>"
                "  <a class='del' href='qbrowse://cookies/delete?domain=%3'>Delete</a>"
                "</div>"
            ).arg(safe, safe.left(1).toUpper(), enc);
        }
    }

    const QString banner = notice.isEmpty()
        ? QString()
        : QString("<div class='notice'>%1</div>").arg(notice.toHtmlEscaped());

    return QString(
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>Cookies &amp; Site Data</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F5F7FB; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
        ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
        "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
        ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
        "  font-size: 17px; font-weight: 700; color: #0B192C; }"
        ".search-wrap { flex: 1; padding: 0 24px; display: flex; align-items: center; }"
        "#filter { width: 100%; max-width: 680px; height: 36px; padding: 0 12px; "
        "  background: #F1F5F9; border: 1px solid #CBD5E1; color: #0F172A; "
        "  font-size: 13px; outline: none; }"
        "#filter:focus { background: #FFFFFF; border-color: #102542; }"
        ".body { display: flex; flex: 1; width: 100%; }"
        ".sidebar { width: 248px; flex-shrink: 0; background: #FFFFFF; "
        "  border-right: 1px solid #D8E0EA; padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: #1E293B; font-size: 13px; font-weight: 600; "
        "  border-left: 3px solid transparent; }"
        ".nav-item:hover { background: #F1F5F9; }"
        ".nav-item.active { background: #EBF3FE; color: #102542; border-left-color: #102542; }"
        ".nav-danger { color: #991B1B; }"
        ".nav-danger:hover { background: #FEF2F2; }"
        ".main { flex: 1; min-width: 0; width: 100%; background: #FFFFFF; }"
        ".notice { padding: 10px 24px; background: #EBF3FE; border-bottom: 1px solid #CFE0FA; "
        "  color: #102542; font-size: 13px; font-weight: 600; }"
        ".list-head { display: flex; justify-content: space-between; align-items: center; "
        "  padding: 12px 24px; background: #F8FAFC; border-bottom: 1px solid #E2E8F0; "
        "  font-size: 12px; font-weight: 600; color: #475569; text-transform: uppercase; "
        "  letter-spacing: 0.04em; }"
        ".row { display: flex; align-items: center; gap: 14px; width: 100%; "
        "  padding: 12px 24px; border-bottom: 1px solid #EEF2F6; }"
        ".row:hover { background: #F1F5F9; }"
        ".badge { width: 24px; height: 24px; flex-shrink: 0; display: flex; "
        "  align-items: center; justify-content: center; background: #E2E8F0; "
        "  color: #0B192C; font-size: 11px; font-weight: 700; }"
        ".title { flex: 1; min-width: 0; font-size: 14px; font-weight: 500; "
        "  color: #0F172A; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".del { flex-shrink: 0; padding: 4px 10px; border: 1px solid #CBD5E1; "
        "  color: #991B1B; text-decoration: none; font-size: 12px; font-weight: 600; }"
        ".del:hover { background: #FEF2F2; border-color: #991B1B; }"
        ".empty { padding: 48px 24px; color: #64748B; font-size: 14px; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'>"
        "    <div class='brand'>Cookies &amp; Data</div>"
        "    <div class='search-wrap'>"
        "      <input id='filter' type='search' placeholder='Filter domains'>"
        "    </div>"
        "  </header>"
        "  <div class='body'>"
        "    <aside class='sidebar'>"
        "      <a class='nav-item active' href='#all'>Seen domains</a>"
        "      <a class='nav-item nav-danger' href='qbrowse://cookies/clear'>Clear all cookies &amp; cache</a>"
        "    </aside>"
        "    <main class='main'>%1"
        "      <div class='list-head'><span>Domains</span><span id='count'>%2 domain(s)</span></div>"
        "      <div id='rows'>%3</div>"
        "    </main>"
        "  </div>"
        "</div>"
        "<script>"
        "const input = document.getElementById('filter');"
        "const rows = Array.from(document.querySelectorAll('#rows .row'));"
        "const count = document.getElementById('count');"
        "if (input) {"
        "  input.addEventListener('input', () => {"
        "    const q = input.value.trim().toLowerCase();"
        "    let shown = 0;"
        "    for (const r of rows) {"
        "      const match = !q || (r.dataset.search || '').toLowerCase().includes(q);"
        "      r.style.display = match ? 'flex' : 'none';"
        "      if (match) shown++;"
        "    }"
        "    count.textContent = shown + ' domain(s)';"
        "  });"
        "}"
        "</script></body></html>"
    ).arg(banner).arg(domains.size()).arg(rows);
}