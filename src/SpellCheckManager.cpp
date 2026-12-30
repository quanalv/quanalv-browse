#include "SpellCheckManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QWebEngineProfile>

namespace {

void bootstrapDefaultDictionaries(const QString &targetDir) {
    QDir dir(targetDir);
    if (!dir.entryList({"*.bdic"}, QDir::Files).isEmpty()) {
        return;
    }

    // 1. Copy any bundled/system .bdic files from Qt data paths if available.
    const QStringList qtDictDirs = {
        QLibraryInfo::path(QLibraryInfo::DataPath) + "/qtwebengine_dictionaries",
        QCoreApplication::applicationDirPath() + "/qtwebengine_dictionaries",
    };
    for (const QString &srcPath : qtDictDirs) {
        QDir srcDir(srcPath);
        if (!srcDir.exists()) {
            continue;
        }
        const QFileInfoList files = srcDir.entryInfoList({"*.bdic"}, QDir::Files);
        for (const QFileInfo &fi : files) {
            const QString dest = targetDir + "/" + fi.fileName();
            if (!QFile::exists(dest)) {
                QFile::copy(fi.absoluteFilePath(), dest);
            }
        }
    }
    if (!dir.entryList({"*.bdic"}, QDir::Files).isEmpty()) {
        return;
    }

    // 2. If qwebengine_convert_dict is present alongside Hunspell .dic files,
    //    generate en-US.bdic and es-ES.bdic automatically on first run.
    const QString libexecDir = QLibraryInfo::path(QLibraryInfo::LibraryExecutablesPath);
    QString converter = libexecDir + "/qwebengine_convert_dict";
#ifdef Q_OS_WIN
    converter += ".exe";
#endif
    if (!QFileInfo::exists(converter)) {
        converter = QStandardPaths::findExecutable("qwebengine_convert_dict");
    }
    if (converter.isEmpty() || !QFileInfo::exists(converter)) {
        return;
    }

    const QStringList hunspellDirs = QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        "hunspell",
        QStandardPaths::LocateDirectory
    );
    struct LangPair {
        const char *hunspellName;
        const char *bdicName;
    };
    static constexpr LangPair kDefaults[] = {
        {"en_US", "en-US"},
        {"es_ES", "es-ES"},
    };

    for (const LangPair &lp : kDefaults) {
        const QString outPath = targetDir + "/" + QString::fromLatin1(lp.bdicName) + ".bdic";
        if (QFile::exists(outPath)) {
            continue;
        }
        for (const QString &hDir : hunspellDirs) {
            const QString dicPath = hDir + "/" + QString::fromLatin1(lp.hunspellName) + ".dic";
            const QString affPath = hDir + "/" + QString::fromLatin1(lp.hunspellName) + ".aff";
            if (QFileInfo::exists(dicPath) && QFileInfo::exists(affPath)) {
                QProcess proc;
                proc.start(converter, {dicPath, outPath});
                proc.waitForFinished(8000);
                if (QFileInfo::exists(outPath)) {
                    break;
                }
            }
        }
    }
}

} // namespace

QString SpellCheckManager::dictionariesDir() {
    const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/dictionaries";
    QDir().mkpath(dir);
    return dir;
}

void SpellCheckManager::initializeEnvironment() {
    const QString dir = dictionariesDir();
    bootstrapDefaultDictionaries(dir);
    if (!qEnvironmentVariableIsSet("QTWEBENGINE_DICTIONARIES_PATH") ||
        qEnvironmentVariable("QTWEBENGINE_DICTIONARIES_PATH").trimmed().isEmpty()) {
        qputenv("QTWEBENGINE_DICTIONARIES_PATH", dir.toUtf8());
    }
}

QStringList SpellCheckManager::availableDictionaries() {
    QSet<QString> found;
    QStringList searchDirs = {dictionariesDir()};
    const QString envDir = qEnvironmentVariable("QTWEBENGINE_DICTIONARIES_PATH").trimmed();
    if (!envDir.isEmpty() && !searchDirs.contains(envDir)) {
        searchDirs.append(envDir);
    }

    for (const QString &path : searchDirs) {
        QDir dir(path);
        if (!dir.exists()) {
            continue;
        }
        const QFileInfoList files = dir.entryInfoList({"*.bdic"}, QDir::Files);
        for (const QFileInfo &fi : files) {
            found.insert(fi.completeBaseName());
        }
    }

    QStringList list = found.values();
    list.sort(Qt::CaseInsensitive);
    return list;
}

QString SpellCheckManager::importDictionary(QWidget *parent) {
    const QString src = QFileDialog::getOpenFileName(
        parent,
        "Import Spellcheck Dictionary",
        QString(),
        "Qt WebEngine Dictionaries (*.bdic)"
    );
    if (src.isEmpty()) {
        return QString();
    }

    const QFileInfo fi(src);
    const QString dest = dictionariesDir() + "/" + fi.fileName();
    if (QFile::exists(dest)) {
        QFile::remove(dest);
    }
    if (!QFile::copy(src, dest)) {
        return QString();
    }
    return fi.completeBaseName();
}

void SpellCheckManager::apply(QWebEngineProfile *profile,
                              bool enabled,
                              const QString &language) {
    if (!profile) {
        return;
    }
    profile->setSpellCheckEnabled(enabled);
    if (!enabled) {
        return;
    }

    const QStringList dicts = availableDictionaries();
    QString chosen = language.trimmed();
    if (!dicts.isEmpty()) {
        if (chosen.isEmpty() || !dicts.contains(chosen)) {
            chosen = dicts.contains("en-US") ? QStringLiteral("en-US") : dicts.first();
        }
        profile->setSpellCheckLanguages({chosen});
    } else if (!chosen.isEmpty()) {
        profile->setSpellCheckLanguages({chosen});
    }
}
