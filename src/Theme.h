#pragma once

#include <QList>
#include <QString>

class QLineEdit;
class QProgressBar;
class QTabWidget;
class QToolBar;
class QToolButton;
class QWidget;

// Portable Qt Style Sheets (QSS) for Light Mode, Dark (Deep Navy), and System themes.
namespace Theme {

enum class Mode {
    Light,
    Dark,
    System
};

struct ChromeWidgets {
    QWidget *centralHost = nullptr;
    QWidget *urlBand = nullptr;
    QLineEdit *addressBar = nullptr;
    QWidget *actionBar = nullptr;
    QList<QToolButton *> actionButtons;
    QToolBar *bookmarksBar = nullptr;
    QTabWidget *tabs = nullptr;
    QProgressBar *loadBar = nullptr;
};

Mode parseMode(const QString &value);
QString modeToString(Mode mode);
bool isDarkActive(Mode mode);
void syncColorScheme(Mode mode);

QString toolbarStyleSheet(bool dark = false);
QString bookmarksBarStyleSheet(bool dark = false);
QString tabWidgetStyleSheet(bool dark = false);

void applyChrome(const ChromeWidgets &chrome, Mode mode);

} // namespace Theme
