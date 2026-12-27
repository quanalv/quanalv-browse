#pragma once

#include <QString>

struct UpdateStatus {
    QString repoPath;
    QString localCommit;
    QString remoteCommit;
    QString latestSummary;
    bool updateAvailable = false;
    QString error;
};

class UpdatesPage {
public:
    static QString defaultRepoPath();
    static UpdateStatus check();
    static bool launchSelfUpdate(const QString &repoPath, QString *errorOut = nullptr);
    static bool consumeCompletedUpdate(QString *htmlOut);
    static QString html(const UpdateStatus &status,
                        const QString &notice = QString(),
                        const QString &pageTitle = QStringLiteral("Updates"));
};