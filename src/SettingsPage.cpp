#include "SettingsPage.h"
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
    const QString safeStartup = settings.startupUrl.toHtmlEscaped();
    const QString banner = savedNotice ? "<div class='notice'>Settings saved.</div>" : "";
    const QString spellChecked = settings.spellCheckEnabled ? "checked" : "";
    const QStringList dicts = SpellCheckManager::availableDictionaries();
    QString dictOptions;
    if (dicts.isEmpty()) {
        const QString fallback = settings.spellCheckLanguage.isEmpty()
            ? QStringLiteral("en-US")
            : settings.spellCheckLanguage;
        dictOptions = QString("<option value='%1' selected>%1 (no .bdic found yet)</option>")
                          .arg(fallback.toHtmlEscaped());
    } else {
        for (const QString &dict : dicts) {
            const QString sel = (dict == settings.spellCheckLanguage) ? "selected" : "";
            dictOptions += QString("<option value='%1' %2>%1</option>")
                               .arg(dict.toHtmlEscaped(), sel);
        }
    }
    const QString safeDictDir = SpellCheckManager::dictionariesDir().toHtmlEscaped();

    return QString(
        "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Settings</title>"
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
        "    <aside class='sidebar'><a class='nav-item' href='#general'>General</a><a class='nav-item' href='qbrowse://updates'>Updates</a></aside>"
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
        "        <div class='row'><div><div class='label'>Display language</div>"
        "          <div class='desc'>Defaults to English unless changed here</div></div>"
        "          <select name='lang'><option value='en' %6>English (Default)</option>"
        "          <option value='es' %7>Español</option></select></div>"
        "        <div class='section-head'>Spellcheck</div>"
        "        <div class='row'><div><div class='label'>Enable spellcheck</div>"
        "          <div class='desc'>Underline misspelled words in text inputs and suggest corrections</div></div>"
        "          <input type='checkbox' name='spellcheck' value='1' %9></div>"
        "        <div class='row'><div><div class='label'>Dictionary (.bdic)</div>"
        "          <div class='desc'>Folder: %11 &nbsp;|&nbsp; <a href='qbrowse://settings/import-dict' style='color:#102542;font-weight:600;'>Import .bdic...</a></div></div>"
        "          <select name='spelllang'>%10</select></div>"
        "        <div class='actions'><button type='submit'>Save settings</button></div>"
        "      </form>"
        "    </main>"
        "  </div>"
        "</div></body></html>"
    ).arg(banner, googleSel, ddgSel, safeStartup, bmChecked, enSel, esSel, restoreChecked)
     .arg(spellChecked, dictOptions, safeDictDir);
}