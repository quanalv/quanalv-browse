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
    const QString lightSel = settings.theme == "light" ? "selected" : "";
    const QString darkSel = settings.theme == "dark" ? "selected" : "";
    const QString sysSel = settings.theme == "system" ? "selected" : "";
    const bool dark = Theme::isDarkActive(Theme::parseMode(settings.theme));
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

    const QString cssVars = dark
        ? QStringLiteral(
              ":root { --bg: #0B192C; --surface: #102542; --surface-alt: #162E4D; "
              "--border: #1E3A5F; --text: #F8FAFC; --muted: #CBD5E1; --accent: #5C8EC4; "
              "--accent-bg: #1E3A5F; --btn-bg: #2F66A3; --btn-border: #5C8EC4; }")
        : QStringLiteral(
              ":root { --bg: #F5F7FB; --surface: #FFFFFF; --surface-alt: #F8FAFC; "
              "--border: #D8E0EA; --text: #0F172A; --muted: #64748B; --accent: #102542; "
              "--accent-bg: #EBF3FE; --btn-bg: #102542; --btn-border: #0B192C; }");

    QString out = QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Settings</title>"
        "<style>"
        "{{CSS_VARS}}"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "html, body { margin: 0; padding: 0; background: var(--bg); color: var(--text); "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; font-size: 14px; }"
        ".app { display: flex; flex-direction: column; min-height: 100vh; }"
        ".topbar { display: flex; align-items: center; height: 58px; "
        "  background: var(--surface); border-bottom: 1px solid var(--border); }"
        ".brand { width: 248px; padding: 0 22px; font-size: 18px; font-weight: 700; color: var(--text); }"
        ".body { display: flex; flex: 1; }"
        ".sidebar { width: 248px; background: var(--surface); border-right: 1px solid var(--border); padding: 12px 0; }"
        ".nav-item { display: block; padding: 11px 22px; text-decoration: none; "
        "  color: var(--text); background: var(--accent-bg); font-weight: 600; border-left: 3px solid var(--accent); }"
        ".main { flex: 1; background: var(--surface); }"
        ".section-head { padding: 12px 24px; background: var(--surface-alt); border-bottom: 1px solid var(--border); "
        "  font-size: 12px; font-weight: 600; color: var(--muted); text-transform: uppercase; }"
        ".row { display: flex; justify-content: space-between; align-items: center; "
        "  gap: 20px; padding: 14px 24px; border-bottom: 1px solid var(--border); }"
        ".label { font-weight: 600; }.desc { font-size: 12px; color: var(--muted); margin-top: 3px; }"
        ".inline-ctrl { display: flex; align-items: center; gap: 8px; }"
        "select, input[type='text'] { width: 240px; height: 34px; padding: 0 10px; "
        "  border: 1px solid var(--border); background: var(--surface-alt); color: var(--text); }"
        ".actions { padding: 16px 24px; background: var(--surface); border-top: 1px solid var(--border); "
        "  position: sticky; bottom: 0; }"
        "button { padding: 8px 16px; border: 1px solid var(--btn-border); background: var(--btn-bg); "
        "  color: #FFFFFF; font-weight: 600; cursor: pointer; height: 34px; }"
        "button:hover { opacity: 0.92; }"
        ".notice { padding: 10px 24px; background: var(--accent-bg); border-bottom: 1px solid var(--border); "
        "  color: var(--text); font-weight: 600; }"
        "</style></head><body>"
        "<div class='app'>"
        "  <header class='topbar'><div class='brand'>Settings</div></header>"
        "  <div class='body'>"
        "    <aside class='sidebar'><a class='nav-item' href='#general'>General</a><a class='nav-item' href='qbrowse://updates'>Updates</a></aside>"
        "    <main class='main'>{{BANNER}}"
        "      <form id='settingsForm' action='qbrowse://settings/save' method='get' onsubmit='submitSettings(event)'>"
        "        <div class='section-head'>Search &amp; Startup</div>"
        "        <div class='row'><div><div class='label'>Address bar search engine</div>"
        "          <div class='desc'>Used for plain search terms in the top bar</div></div>"
        "          <select id='engine' name='engine'><option value='google' {{GOOGLE_SEL}}>Google</option>"
        "          <option value='duckduckgo' {{DDG_SEL}}>DuckDuckGo</option></select></div>"
        "        <div class='row'><div><div class='label'>Default tab URL</div>"
        "          <div class='desc'>Used when opening a URL manually</div></div>"
        "          <input id='startup' type='text' name='startup' value='{{STARTUP}}'></div>"
        "        <div class='row'><div><div class='label'>Restore previous tabs on startup</div>"
        "          <div class='desc'>Reopen open tabs when launching Quanalv Browse</div></div>"
        "          <input id='restore' type='checkbox' name='restore' value='1' {{RESTORE_CHK}}></div>"
        "        <div class='section-head'>Appearance &amp; Language</div>"
        "        <div class='row'><div><div class='label'>Theme</div>"
        "          <div class='desc'>Switch between Light Mode, Deep Navy Dark Mode, or follow your OS</div></div>"
        "          <div class='inline-ctrl'>"
        "            <select id='theme' name='theme'>"
        "              <option value='light' {{LIGHT_SEL}}>Light (Default)</option>"
        "              <option value='dark' {{DARK_SEL}}>Dark (Deep Navy)</option>"
        "              <option value='system' {{SYS_SEL}}>System</option>"
        "            </select>"
        "            <button type='button' onclick='submitSettings()'>Apply Theme</button>"
        "          </div></div>"
        "        <div class='row'><div><div class='label'>Show bookmarks bar</div>"
        "          <div class='desc'>Display saved bookmarks below the toolbar</div></div>"
        "          <input id='bookmarks' type='checkbox' name='bookmarks' value='1' {{BM_CHK}}></div>"
        "        <div class='row'><div><div class='label'>Display language</div>"
        "          <div class='desc'>Defaults to English unless changed here</div></div>"
        "          <select id='lang' name='lang'><option value='en' {{EN_SEL}}>English (Default)</option>"
        "          <option value='es' {{ES_SEL}}>Español</option></select></div>"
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
        "</div>"
        "<script>"
        "function submitSettings(ev) {"
        "  if (ev) ev.preventDefault();"
        "  const p = new URLSearchParams();"
        "  p.set('engine', document.getElementById('engine').value);"
        "  p.set('startup', document.getElementById('startup').value);"
        "  if (document.getElementById('restore').checked) p.set('restore', '1');"
        "  p.set('theme', document.getElementById('theme').value);"
        "  if (document.getElementById('bookmarks').checked) p.set('bookmarks', '1');"
        "  p.set('lang', document.getElementById('lang').value);"
        "  window.location.href = 'qbrowse://settings/save?' + p.toString();"
        "}"
        "</script>"
        "</body></html>"
    );

    out.replace(QStringLiteral("{{CSS_VARS}}"), cssVars);
    out.replace(QStringLiteral("{{BANNER}}"), banner);
    out.replace(QStringLiteral("{{GOOGLE_SEL}}"), googleSel);
    out.replace(QStringLiteral("{{DDG_SEL}}"), ddgSel);
    out.replace(QStringLiteral("{{STARTUP}}"), safeStartup);
    out.replace(QStringLiteral("{{RESTORE_CHK}}"), restoreChecked);
    out.replace(QStringLiteral("{{LIGHT_SEL}}"), lightSel);
    out.replace(QStringLiteral("{{DARK_SEL}}"), darkSel);
    out.replace(QStringLiteral("{{SYS_SEL}}"), sysSel);
    out.replace(QStringLiteral("{{BM_CHK}}"), bmChecked);
    out.replace(QStringLiteral("{{EN_SEL}}"), enSel);
    out.replace(QStringLiteral("{{ES_SEL}}"), esSel);
    return out;
        "</div></body></html>"
    ).arg(banner, googleSel, ddgSel, safeStartup, bmChecked, enSel, esSel, restoreChecked)
     .arg(spellChecked, dictOptions, safeDictDir);
}