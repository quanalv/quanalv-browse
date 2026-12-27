#include "UpdatesPage.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

namespace {
QString runGit(const QString &repoPath, const QStringList &args, int *exitCode = nullptr) {
    QProcess proc;
    proc.setWorkingDirectory(repoPath);
    proc.start("git", args);
    proc.waitForFinished(15000);
    if (exitCode) { *exitCode = proc.exitCode(); }
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

QString readUpdateNotes(const QString &repoPath) {
    const QStringList candidates = {
        QCoreApplication::applicationDirPath() + "/resources/update-notes.txt",
        repoPath + "/resources/update-notes.txt"
    };
    for (const QString &path : candidates) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            const QString text = QString::fromUtf8(f.readAll()).trimmed();
            if (!text.isEmpty()) {
                return text;
            }
        }
    }
    return QStringLiteral("Quanalv Browse is now running the latest update.");
}
} // namespace

QString UpdatesPage::defaultRepoPath() {
    QSettings store;
    const QString saved = store.value("updates/repoPath").toString().trimmed();
    if (!saved.isEmpty() && QDir(saved + "/.git").exists()) { return saved; }
    const QString cwd = QDir::currentPath();
    if (QDir(cwd + "/.git").exists()) { return cwd; }
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return home + "/OneDrive/Documents/molcoreos/quanalv-browse";
}

UpdateStatus UpdatesPage::check() {
    UpdateStatus s;
    s.repoPath = defaultRepoPath();
    if (!QDir(s.repoPath + "/.git").exists()) {
        s.error = "Could not find the Quanalv Browse folder on this computer.";
        return s;
    }
    int fetchCode = 0;
    runGit(s.repoPath, {"fetch", "origin", "main"}, &fetchCode);
    if (fetchCode != 0) {
        s.error = "Could not check for updates right now. Check your internet connection and try again.";
        return s;
    }
    s.localCommit = runGit(s.repoPath, {"rev-parse", "--short", "HEAD"});
    s.remoteCommit = runGit(s.repoPath, {"rev-parse", "--short", "origin/main"});
    s.latestSummary = runGit(s.repoPath, {"log", "-1", "--pretty=%s", "origin/main"});
    const int aheadCount = runGit(s.repoPath, {"rev-list", "--count", "HEAD..origin/main"}).toInt();
    s.updateAvailable = (aheadCount > 0);
    return s;
}

bool UpdatesPage::launchSelfUpdate(const QString &repoPath, QString *errorOut) {
#ifdef Q_OS_WIN
    const QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QDir().mkpath(tempDir);
    const QString scriptPath = tempDir + "/quanalv-browse-update.ps1";
    const QString installDir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
    const QString nativeRepo = QDir::toNativeSeparators(repoPath);

    const QString script = QString(
        "$ErrorActionPreference = 'Stop'\r\n"
        "Start-Sleep -Seconds 1\r\n"
        "Stop-Process -Name quanalv-browse, QtWebEngineProcess -Force -ErrorAction SilentlyContinue\r\n"
        "Set-Location -LiteralPath '%1'\r\n"
        "git checkout main\r\n"
        "git pull origin main\r\n"
        "$vsCmake = 'C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe'\r\n"
        "$vsNinja = 'C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\Ninja'\r\n"
        "cmd /c \"call `\"C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\Common7\\Tools\\VsDevCmd.bat`\" -arch=x64 >nul && `\"$vsCmake`\" -B build -G Ninja -DCMAKE_MAKE_PROGRAM=`\"$vsNinja\\ninja.exe`\" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=`\"C:\\Qt\\6.12.1\\msvc2022_64`\" && `\"$vsCmake`\" --build build\"\r\n"
        "if ($LASTEXITCODE -eq 0) {\r\n"
        "    $dst = '%2'\r\n"
        "    New-Item -ItemType Directory -Path \"$dst\\resources\" -Force | Out-Null\r\n"
        "    Copy-Item \"$PWD\\build\\quanalv-browse.exe\" $dst -Force\r\n"
        "    if (Test-Path \"$PWD\\resources\\newtab.html\") {\r\n"
        "        Copy-Item \"$PWD\\resources\\newtab.html\" \"$dst\\resources\\newtab.html\" -Force\r\n"
        "    }\r\n"
        "    if (Test-Path \"$PWD\\resources\\update-notes.txt\") {\r\n"
        "        Copy-Item \"$PWD\\resources\\update-notes.txt\" \"$dst\\resources\\update-notes.txt\" -Force\r\n"
        "    }\r\n"
        "    $reg = 'HKCU:\\Software\\Quanalv\\Quanalv Browse\\updates'\r\n"
        "    New-Item -Path $reg -Force | Out-Null\r\n"
        "    Set-ItemProperty -Path $reg -Name 'justUpdated' -Value 1 -Type DWord\r\n"
        "    Start-Process \"$dst\\quanalv-browse.exe\"\r\n"
        "}\r\n"
    ).arg(nativeRepo, installDir);

    QFile file(scriptPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) { *errorOut = "Could not start the update helper."; }
        return false;
    }
    file.write(script.toUtf8());
    file.close();

    return QProcess::startDetached(
        "powershell.exe",
        {"-NoProfile", "-ExecutionPolicy", "Bypass", "-File", scriptPath}
    );
#else
    const QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QDir().mkpath(tempDir);
    const QString scriptPath = tempDir + "/quanalv-browse-update.sh";
    const QString installDir = QCoreApplication::applicationDirPath();
    const QString configDir =
        QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/Quanalv";
    QDir().mkpath(configDir);
    const QString confFile = configDir + "/Quanalv Browse.conf";

    const QString script = QString(
        "#!/bin/sh\n"
        "set -e\n"
        "sleep 1\n"
        "pkill -x quanalv-browse 2>/dev/null || true\n"
        "cd '%1'\n"
        "git checkout main\n"
        "git pull origin main\n"
        "cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release\n"
        "cmake --build build\n"
        "mkdir -p '%2/resources'\n"
        "cp -f build/quanalv-browse '%2/quanalv-browse'\n"
        "[ -f resources/newtab.html ] && cp -f resources/newtab.html '%2/resources/newtab.html' || true\n"
        "[ -f resources/update-notes.txt ] && cp -f resources/update-notes.txt '%2/resources/update-notes.txt' || true\n"
        "printf '[updates]\\njustUpdated=1\\n' > '%3'\n"
        "nohup '%2/quanalv-browse' >/dev/null 2>&1 &\n"
    ).arg(repoPath, installDir, confFile);

    QFile file(scriptPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) { *errorOut = "Could not start the update helper."; }
        return false;
    }
    file.write(script.toUtf8());
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    file.close();

    return QProcess::startDetached("/bin/sh", {scriptPath});
#endif
}

bool UpdatesPage::consumeCompletedUpdate(QString *htmlOut) {
    QSettings store;
    if (store.value("updates/justUpdated", 0).toInt() == 0) {
        return false;
    }
    store.setValue("updates/justUpdated", 0);
    store.sync();

    if (htmlOut) {
        const QString bodyText = readUpdateNotes(defaultRepoPath()).toHtmlEscaped().replace("\n", "<br>");
        *htmlOut = QString(
            "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Update Complete</title>"
            "<style>"
            "* { box-sizing: border-box; border-radius: 0px !important; }"
            "body { margin: 0; padding: 48px 56px; background: #FFFFFF; color: #0F172A; "
            "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; line-height: 1.6; }"
            "h1 { margin: 0 0 14px 0; font-size: 26px; font-weight: 700; color: #0B192C; }"
            "p { margin: 0; max-width: 680px; font-size: 15px; color: #334155; }"
            "</style></head><body>"
            "<h1>Update Complete</h1>"
            "<p>%1</p>"
            "</body></html>"
        ).arg(bodyText);
    }
    return true;
}

QString UpdatesPage::html(const UpdateStatus &status,
                          const QString &notice,
                          const QString &pageTitle) {
    const QString headline = !status.error.isEmpty()
        ? QStringLiteral("Couldn't check for updates")
        : (status.updateAvailable
            ? QStringLiteral("A new update is ready")
            : QStringLiteral("You're up to date"));
    const QString summary = !status.error.isEmpty()
        ? status.error.toHtmlEscaped()
        : (status.updateAvailable
            ? QString("Latest change: %1").arg(
                status.latestSummary.isEmpty()
                    ? QStringLiteral("New improvements are ready to install.")
                    : status.latestSummary.toHtmlEscaped())
            : readUpdateNotes(status.repoPath).toHtmlEscaped().replace("\n", "<br>"));
    const QString banner = notice.isEmpty()
        ? QString()
        : QString("<p class='notice'>%1</p>").arg(notice.toHtmlEscaped());
    const QString installBtn = (status.error.isEmpty() && status.updateAvailable)
        ? "<a class='btn primary' href='qbrowse://updates/install'>Update and restart</a>"
        : QString();

    return QString(
        "<!DOCTYPE html><html><head><meta charset='utf-8'><title>%1</title>"
        "<style>"
        "* { box-sizing: border-box; border-radius: 0px !important; }"
        "body { margin: 0; padding: 48px 56px; background: #FFFFFF; color: #0F172A; "
        "  font-family: system-ui, -apple-system, 'Segoe UI', sans-serif; line-height: 1.6; }"
        "h1 { margin: 0 0 12px 0; font-size: 26px; font-weight: 700; color: #0B192C; }"
        "p { margin: 0 0 22px 0; max-width: 680px; font-size: 15px; color: #334155; }"
        ".notice { padding: 10px 14px; background: #EBF3FE; border: 1px solid #CFE0FA; color: #102542; }"
        ".actions { display: flex; gap: 10px; }"
        ".btn { padding: 9px 16px; border: 1px solid #CBD5E1; background: #FFFFFF; "
        "  color: #0F172A; text-decoration: none; font-size: 13px; font-weight: 600; }"
        ".primary { background: #102542; border-color: #0B192C; color: #FFFFFF; }"
        "</style></head><body>"
        "<h1>%2</h1>"
        "%3"
        "<p>%4</p>"
        "<div class='actions'>"
        "  <a class='btn' href='qbrowse://updates/check'>Check again</a>%5"
        "</div>"
        "</body></html>"
    ).arg(pageTitle.toHtmlEscaped(), headline, banner, summary, installBtn);
}