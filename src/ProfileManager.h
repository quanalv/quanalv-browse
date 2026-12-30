#pragma once

#include <QString>
#include <QVector>

class QWidget;

struct BrowserProfile {
    QString id;
    QString name;
    QString color = "#102542";
};

class ProfileManager {
public:
    static QVector<BrowserProfile> loadProfiles();
    static void saveProfiles(const QVector<BrowserProfile> &profiles);
    static BrowserProfile createProfile(const QString &name, const QString &color = "#102542");
    static bool removeProfile(const QString &id);

    static void setActiveProfile(const BrowserProfile &profile);
    static BrowserProfile activeProfile();
    static QString activeDataDir();
    static QString profileDataDir(const QString &id);

    // Displays the startup profile picker screen before the main browser window
    // opens (even when only a single profile exists). Returns true if a profile
    // was chosen, or false if the user closed/cancelled the picker.
    static bool execProfilePicker(QWidget *parent = nullptr);
};
