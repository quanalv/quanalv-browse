#include <QDir>
#include <QIcon>
#include <QPixmap>
#include <QApplication>
#include "BrowserWindow.h"
#include "ProfileManager.h"
#include "SpellCheckManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    { const QString p = QCoreApplication::applicationDirPath() + "/resources/quanalv-browse.png"; const QPixmap pm(QPixmap(p).isNull() ? QPixmap("resources/quanalv-browse.png") : QPixmap(p)); if (!pm.isNull()) { app.setWindowIcon(QIcon(pm)); } }
    QApplication::setOrganizationName("Quanalv");
    QApplication::setApplicationName("Quanalv Browse");
    QApplication::setApplicationVersion("0.1.0");

    if (!ProfileManager::execProfilePicker()) {
        return 0;
    }
    SpellCheckManager::initializeEnvironment();

    BrowserWindow window;
    window.resize(1280, 800);
    window.show();

    return app.exec();
}
