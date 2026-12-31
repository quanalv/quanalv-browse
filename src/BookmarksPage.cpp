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
        "<!DOCTYPE html><html><head><meta charset='utf-8'><link rel='icon' type='image/png' href='data:image/png;base64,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'>"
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