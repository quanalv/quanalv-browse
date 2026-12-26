#include "SessionStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

QString SessionStore::filePath() {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);
    return dataDir + "/session.json";
}

SavedSession SessionStore::load() {
    SavedSession result;
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return result;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return result;
    }
    const QJsonObject obj = doc.object();
    const QJsonArray arr = obj.value("tabs").toArray();
    for (const QJsonValue &entry : arr) {
        const QString raw = entry.toString().trimmed();
        result.tabs.push_back(raw.isEmpty() ? QUrl() : QUrl(raw));
    }
    result.activeIndex = obj.value("activeIndex").toInt(0);
    return result;
}

void SessionStore::save(const QList<QUrl> &tabs, int activeIndex) {
    QJsonArray arr;
    for (const QUrl &url : tabs) {
        if (url.isEmpty() || url.scheme() == "about") {
            arr.push_back(QString());
        } else {
            arr.push_back(url.toString());
        }
    }
    QJsonObject obj;
    obj["tabs"] = arr;
    obj["activeIndex"] = activeIndex;

    QFile file(filePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    }
}

void SessionStore::clear() {
    QFile::remove(filePath());
}