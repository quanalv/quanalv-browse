#include "NewTabPage.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

QUrl NewTabPage::url() {
    const QString installed = QCoreApplication::applicationDirPath() + "/resources/newtab.html";
    if (QFileInfo::exists(installed)) {
        return QUrl::fromLocalFile(QFileInfo(installed).absoluteFilePath());
    }
    const QString local = QDir::currentPath() + "/resources/newtab.html";
    return QUrl::fromLocalFile(QFileInfo(local).absoluteFilePath());
}

bool NewTabPage::isNewTabUrl(const QUrl &url) {
    if (!url.isLocalFile()) {
        return url.scheme() == "qbrowse" && url.host() == "newtab";
    }
    return url.toLocalFile().endsWith("/resources/newtab.html", Qt::CaseInsensitive);
}