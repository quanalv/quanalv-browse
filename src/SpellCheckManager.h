#pragma once

#include <QString>
#include <QStringList>

class QWebEngineProfile;
class QWidget;

class SpellCheckManager {
public:
    static QString dictionariesDir();
    static void initializeEnvironment();
    static QStringList availableDictionaries();
    static QString importDictionary(QWidget *parent);
    static void apply(QWebEngineProfile *profile, bool enabled, const QString &language);
};
