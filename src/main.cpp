#include <QApplication>
#include "BrowserWindow.h"
#include "SpellCheckManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Quanalv");
    QApplication::setApplicationName("Quanalv Browse");
    QApplication::setApplicationVersion("0.1.0");

    SpellCheckManager::initializeEnvironment();

    BrowserWindow window;
    window.resize(1280, 800);
    window.show();

    return app.exec();
}
