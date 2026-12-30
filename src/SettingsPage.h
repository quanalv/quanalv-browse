#pragma once

#include <QString>
#include <QUrl>

struct BrowserSettings {
    QString searchEngine = "google";
    QString startupUrl = "https://google.com";
    bool showBookmarksBar = true;
    bool restoreSession = true;
    QString language = "en";
    QString theme = "light";
    bool spellCheckEnabled = true;
    QString spellCheckLanguage = "en-US";
};

class SettingsPage {
public:
    static BrowserSettings load();
    static void save(const BrowserSettings &settings);
    static QUrl searchUrlFor(const QString &query, const BrowserSettings &settings);
    static QString html(const BrowserSettings &settings, bool savedNotice = false);
};