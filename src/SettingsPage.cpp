#include "SettingsPage.h"
#include "Theme.h"
#include "SpellCheckManager.h"

#include <QSettings>
#include <QUrlQuery>

BrowserSettings SettingsPage::load() {
    QSettings store;
    BrowserSettings s;
    s.searchEngine = store.value("search/engine", "google").toString();
    if (s.searchEngine != "google" && s.searchEngine != "duckduckgo") {
        s.searchEngine = "google";
    }
    s.startupUrl = store.value("startup/url", "https://google.com").toString().trimmed();
    if (s.startupUrl.isEmpty()) {
        s.startupUrl = "https://google.com";
    }
    s.showBookmarksBar = store.value("ui/showBookmarksBar", true).toBool();
    s.restoreSession = store.value("startup/restoreSession", true).toBool();
    s.language = store.value("ui/language", "en").toString() == "es" ? "es" : "en";
    s.theme = Theme::modeToString(Theme::parseMode(store.value("ui/theme", "light").toString()));
    s.spellCheckEnabled = store.value("spellcheck/enabled", true).toBool();
    s.spellCheckLanguage = store.value("spellcheck/language", "en-US").toString().trimmed();
    if (s.spellCheckLanguage.isEmpty()) {
        s.spellCheckLanguage = "en-US";
    }
    return s;
}

void SettingsPage::save(const BrowserSettings &settings) {
    QSettings store;
    store.setValue("search/engine", settings.searchEngine == "duckduckgo" ? "duckduckgo" : "google");
    store.setValue("startup/url", settings.startupUrl.trimmed().isEmpty()
        ? QStringLiteral("https://google.com")
        : settings.startupUrl.trimmed());
    store.setValue("ui/showBookmarksBar", settings.showBookmarksBar);
    store.setValue("startup/restoreSession", settings.restoreSession);
    store.setValue("ui/language", settings.language == "es" ? "es" : "en");
    store.setValue("ui/theme", Theme::modeToString(Theme::parseMode(settings.theme)));
    store.setValue("spellcheck/enabled", settings.spellCheckEnabled);
    store.setValue("spellcheck/language", settings.spellCheckLanguage.trimmed().isEmpty()
        ? QStringLiteral("en-US")
        : settings.spellCheckLanguage.trimmed());
    store.sync();
}

QUrl SettingsPage::searchUrlFor(const QString &query, const BrowserSettings &settings) {
    QUrl url(settings.searchEngine == "duckduckgo"
        ? "https://duckduckgo.com"
        : "https://google.com");
    QUrlQuery q;
    q.addQueryItem("q", query);
    url.setQuery(q);
    return url;
}

QString SettingsPage::html(const BrowserSettings &settings, bool savedNotice) {
    const QString googleSel = settings.searchEngine == "google" ? "selected" : "";
    const QString ddgSel = settings.searchEngine == "duckduckgo" ? "selected" : "";
    const QString bmChecked = settings.showBookmarksBar ? "checked" : "";
    const QString restoreChecked = settings.restoreSession ? "checked" : "";
    const QString enSel = settings.language == "es" ? "" : "selected";
    const QString esSel = settings.language == "es" ? "selected" : "";
    const QString spellChecked = settings.spellCheckEnabled ? "checked" : "";
    const QString safeStartup = settings.startupUrl.toHtmlEscaped();
    const QString safeTheme = Theme::modeToString(Theme::parseMode(settings.theme)).toHtmlEscaped();
    const QString safeSpellLang = settings.spellCheckLanguage.toHtmlEscaped();
    const QString banner = savedNotice ? "<div class='notice'>Settings saved.</div>" : "";

    return QString(
        "<!DOCTYPE html><html><head><meta charset='utf-8'><link rel='icon' type='image/png' href='data:image/png;base64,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'><title>Settings</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; background: #F5F7FB; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; min-height: 100vh; }"
        ".topbar { display: flex; align-items: center; height: 58px; "
        "  background: #FFFFFF; border-bottom: 1px solid #D8E0EA; }"
        ".brand { width: 248px; padding: 0 22px; font-size: 18px; font-weight: 700; color: #0B192C; }"
        ".body { display: flex; flex: 1; }"
        ".sidebar { width: 248px; background: #FFFFFF; border-right: 1px solid #D8E0EA; padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: #102542; background: #EBF3FE; font-weight: 600; border-left: 3px solid #102542; }"
        ".main { flex: 1; background: #FFFFFF; }"
        ".section-head { padding: 12px 24px; background: #F8FAFC; border-bottom: 1px solid #E2E8F0; "
        "  font-size: 12px; font-weight: 600; color: #475569; text-transform: uppercase; }"
        ".row { display: flex; justify-content: space-between; align-items: center; "
        "  gap: 20px; padding: 16px 24px; border-bottom: 1px solid #EEF2F6; }"
        ".label { font-weight: 600; }.desc { font-size: 12px; color: #64748B; margin-top: 3px; }"
        "select, input[type='text'] { width: 280px; height: 34px; padding: 0 10px; "
        "  border: 1px solid #CBD5E1; background: #F8FAFC; }"
        ".actions { padding: 18px 24px; }"
        "button { padding: 9px 18px; border: 1px solid #0B192C; background: #102542; "
        "  color: #FFFFFF; font-weight: 600; cursor: pointer; }"
        ".notice { padding: 10px 24px; background: #EBF3FE; border-bottom: 1px solid #CFE0FA; "
        "  color: #102542; font-weight: 600; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'><div class='brand'>Settings</div></header>"
        "  <div class='body'>"
        "    <aside class='sidebar'>"
        "      <a class='nav-item' href='#general'>General</a>"
        "      <a class='nav-item' href='qbrowse://updates'>Updates</a>"
        "    </aside>"
        "    <main class='main'>%1"
        "      <form action='qbrowse://settings/save' method='get'>"
        "        <div class='section-head'>Search &amp; Startup</div>"
        "        <div class='row'><div><div class='label'>Address bar search engine</div>"
        "          <div class='desc'>Used for plain search terms in the top bar</div></div>"
        "          <select name='engine'><option value='google' %2>Google</option>"
        "          <option value='duckduckgo' %3>DuckDuckGo</option></select></div>"
        "        <div class='row'><div><div class='label'>Default tab URL</div>"
        "          <div class='desc'>Used when opening a URL manually</div></div>"
        "          <input type='text' name='startup' value='%4'></div>"
        "        <div class='row'><div><div class='label'>Restore previous tabs on startup</div>"
        "          <div class='desc'>Reopen open tabs when launching Quanalv Browse</div></div>"
        "          <input type='checkbox' name='restore' value='1' %8></div>"
        "        <div class='section-head'>Appearance &amp; Language</div>"
        "        <div class='row'><div><div class='label'>Show bookmarks bar</div>"
        "          <div class='desc'>Display saved bookmarks below the toolbar</div></div>"
        "          <input type='checkbox' name='bookmarks' value='1' %5></div>"
        "        <div class='row'><div><div class='label'>Theme</div>"
        "          <div class='desc'>Color theme mode (light, dark, or system)</div></div>"
        "          <input type='text' name='theme' value='%9'></div>"
        "        <div class='row'><div><div class='label'>Display language</div>"
        "          <div class='desc'>Defaults to English unless changed here</div></div>"
        "          <select name='lang'><option value='en' %6>English (Default)</option>"
        "          <option value='es' %7>Español</option></select></div>"
        "        <div class='row'><div><div class='label'>Enable spellcheck</div>"
        "          <div class='desc'>Highlight misspelled words inside editable fields</div></div>"
        "          <input type='checkbox' name='spellcheck' value='1' %10></div>"
        "        <div class='row'><div><div class='label'>Spellcheck dictionary</div>"
        "          <div class='desc'>BCP-47 locale tag (for example en-US)</div></div>"
        "          <input type='text' name='spelllang' value='%11'></div>"
        "        <div class='actions'><button type='submit'>Save settings</button></div>"
        "      </form>"
        "    </main>"
        "  </div>"
        "</div></body></html>"
    ).arg(banner, googleSel, ddgSel, safeStartup, bmChecked, enSel, esSel, restoreChecked, safeTheme)
     .arg(spellChecked, safeSpellLang);
}