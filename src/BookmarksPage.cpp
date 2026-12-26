#include "BookmarksPage.h"

#include <QRegularExpression>
#include <QUrl>

QString BookmarksPage::html(const QVector<BookmarkItem> &items, const QString &notice) {
    QString rows;
    if (items.isEmpty()) {
        rows = "<div class='empty'>No bookmarks saved yet. Click the star icon on any site to save it.</div>";
    } else {
        for (const BookmarkItem &item : items) {
            const QString rawUrl = item.url.toString();
            const QString safeTitle = item.title.toHtmlEscaped();
            const QString safeUrl = rawUrl.toHtmlEscaped();
            const QString encodedUrl = QString::fromUtf8(QUrl::toPercentEncoding(rawUrl));
            const QString host = item.url.host().isEmpty()
                ? QStringLiteral("Page")
                : item.url.host().toHtmlEscaped();
            const QString badge = host.left(1).toUpper();
            rows += QString(
                "<div class='row' data-search='%3 %1'>"
                "  <span class='badge'>%2</span>"
                "  <a class='title' href='%1'>%3</a>"
                "  <span class='host'>%4</span>"
                "  <a class='del' href='qbrowse://bookmarks/delete?url=%5'>Delete</a>"
                "</div>"
            ).arg(safeUrl, badge, safeTitle, host, encodedUrl);
        }
    }

    const QString banner = notice.isEmpty()
        ? QString()
        : QString("<div class='notice'>%1</div>").arg(notice.toHtmlEscaped());

    return QString(
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>Bookmarks</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; width: 100%; height: 100%; "
        "  background: #F5F7FB; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; width: 100%; min-height: 100vh; }"
        ".topbar { position: sticky; top: 0; z-index: 10; display: flex; align-items: center; "
        "  height: 58px; background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
        ".brand { width: 248px; flex-shrink: 0; padding: 0 22px; "
        "  font-size: 18px; font-weight: 700; color: #0B192C; }"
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
        "  color: #0F172A; text-decoration: none; white-space: nowrap; "
        "  overflow: hidden; text-overflow: ellipsis; }"
        ".title:hover { text-decoration: underline; color: #102542; }"
        ".host { flex-shrink: 0; max-width: 240px; font-size: 12px; color: #64748B; "
        "  white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }"
        ".del { flex-shrink: 0; padding: 4px 10px; border: 1px solid #CBD5E1; "
        "  color: #991B1B; text-decoration: none; font-size: 12px; font-weight: 600; }"
        ".del:hover { background: #FEF2F2; border-color: #991B1B; }"
        ".empty { padding: 48px 24px; color: #64748B; font-size: 14px; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'>"
        "    <div class='brand'>Bookmarks</div>"
        "    <div class='search-wrap'>"
        "      <input id='filter' type='search' placeholder='Search bookmarks'>"
        "    </div>"
        "  </header>"
        "  <div class='body'>"
        "    <aside class='sidebar'>"
        "      <a class='nav-item active' href='#all'>All bookmarks</a>"
        "      <a class='nav-item' href='qbrowse://bookmarks/import'>Import HTML bookmarks</a>"
        "      <a class='nav-item' href='qbrowse://bookmarks/export'>Export HTML bookmarks</a>"
        "    </aside>"
        "    <main class='main'>%1"
        "      <div class='list-head'><span>Saved sites</span><span id='count'>%2 item(s)</span></div>"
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
        "    count.textContent = shown + ' item(s)';"
        "  });"
        "}"
        "</script></body></html>"
    ).arg(banner).arg(items.size()).arg(rows);
}

QString BookmarksPage::exportNetscapeHtml(const QVector<BookmarkItem> &items) {
    QString out =
        "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n"
        "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n"
        "<TITLE>Bookmarks</TITLE>\n"
        "<H1>Bookmarks</H1>\n<DL><p>\n";
    for (const BookmarkItem &item : items) {
        out += QString("    <DT><A HREF=\"%1\">%2</A>\n")
            .arg(item.url.toString().toHtmlEscaped(), item.title.toHtmlEscaped());
    }
    out += "</DL><p>\n";
    return out;
}

QVector<BookmarkItem> BookmarksPage::parseNetscapeHtml(const QString &content) {
    QVector<BookmarkItem> parsed;
    QRegularExpression rx(
        "<A\\s+[^>]*HREF\\s*=\\s*\"([^\"]+)\"[^>]*>(.*?)</A>",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption
    );
    auto it = rx.globalMatch(content);
    while (it.hasNext()) {
        const auto m = it.next();
        const QUrl url = QUrl::fromUserInput(m.captured(1).trimmed());
        const QString title = m.captured(2).trimmed();
        if (url.isValid() && (url.scheme() == "http" || url.scheme() == "https")) {
            parsed.push_back({title.isEmpty() ? url.host() : title, url});
        }
    }
    return parsed;
}