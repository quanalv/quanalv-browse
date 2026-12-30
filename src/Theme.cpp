#include "Theme.h"

#include <QGuiApplication>
#include <QLineEdit>
#include <QProgressBar>
#include <QStyleHints>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

namespace Theme {

Mode parseMode(const QString &value) {
    const QString v = value.trimmed().toLower();
    if (v == "dark") {
        return Mode::Dark;
    }
    if (v == "system") {
        return Mode::System;
    }
    return Mode::Light;
}

QString modeToString(Mode mode) {
    switch (mode) {
    case Mode::Dark: return QStringLiteral("dark");
    case Mode::System: return QStringLiteral("system");
    case Mode::Light:
    default: return QStringLiteral("light");
    }
}

bool isDarkActive(Mode mode) {
    if (mode == Mode::Dark) {
        return true;
    }
    if (mode == Mode::Light) {
        return false;
    }
    if (const QStyleHints *hints = QGuiApplication::styleHints()) {
        return hints->colorScheme() == Qt::ColorScheme::Dark;
    }
    return false;
}

void syncColorScheme(Mode mode) {
    QStyleHints *hints = QGuiApplication::styleHints();
    if (!hints) {
        return;
    }
    if (mode == Mode::Dark) {
        hints->setColorScheme(Qt::ColorScheme::Dark);
    } else if (mode == Mode::Light) {
        hints->setColorScheme(Qt::ColorScheme::Light);
    } else {
        hints->unsetColorScheme();
    }
}

QString toolbarStyleSheet(bool dark) {
    if (dark) {
        return QStringLiteral(
            "QToolBar { background: #0B192C; spacing: 6px; padding: 6px 8px; "
            "border: none; border-bottom: 1px solid #1E3A5F; }"
            "QToolButton { color: #F8FAFC; background: transparent; padding: 5px 9px; "
            "border-radius: 0px; font-weight: 500; }"
            "QToolButton:hover { background: #162E4D; }"
            "QToolButton:pressed { background: #1E3A5F; }"
            "QToolButton:disabled { color: #64748B; }"
            "QLineEdit { background: #102542; color: #F8FAFC; border: 1px solid #2A4A73; "
            "border-radius: 0px; padding: 6px 10px; selection-background-color: #2F66A3; "
            "selection-color: #FFFFFF; }"
            "QLineEdit:focus { border: 1px solid #5C8EC4; }"
        );
    }
    return QStringLiteral(
        "QToolBar { background: #F8F9FA; spacing: 6px; padding: 6px 8px; "
        "border: none; border-bottom: 1px solid #E5E7EB; }"
        "QToolButton { color: #1F2937; background: transparent; padding: 5px 9px; "
        "border-radius: 0px; font-weight: 500; }"
        "QToolButton:hover { background: #F3F4F6; }"
        "QToolButton:pressed { background: #E5E7EB; }"
        "QToolButton:disabled { color: #9CA3AF; }"
        "QLineEdit { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; "
        "border-radius: 0px; padding: 6px 10px; selection-background-color: #DBEAFE; "
        "selection-color: #1F2937; }"
        "QLineEdit:focus { border: 1px solid #102542; }"
    );
}

QString bookmarksBarStyleSheet(bool dark) {
    if (dark) {
        return QStringLiteral(
            "QToolBar { background: #102542; border-bottom: 1px solid #1E3A5F; padding: 2px 6px; }"
            "QToolButton { color: #E2E8F0; background: transparent; padding: 3px 8px; "
            "border-radius: 0px; font-size: 12px; }"
            "QToolButton:hover { background: #1E3A5F; color: #FFFFFF; }"
        );
    }
    return QStringLiteral(
        "QToolBar { background: #F8FAFC; border-bottom: 1px solid #CBD5E1; padding: 2px 6px; }"
        "QToolButton { color: #0F172A; background: transparent; padding: 3px 8px; "
        "border-radius: 0px; font-size: 12px; }"
        "QToolButton:hover { background: #E2E8F0; color: #0B192C; }"
    );
}

QString tabWidgetStyleSheet(bool dark) {
    if (dark) {
        return QStringLiteral(
            "QTabWidget { background: #0B192C; border: none; }"
            "QTabWidget::pane { border: none; border-top: 1px solid #1E3A5F; margin: 0px; padding: 0px; background: #0B192C; }"
            "QTabWidget::tab-bar { alignment: left; left: 0px; top: 0px; background: #0B192C; }"
            "QTabBar { background: #0B192C; color: #CBD5E1; }"
            "QTabBar::tab { margin-top: 0px; margin-bottom: 0px; "
            "  background: #102542; color: #CBD5E1; font-size: 12px; font-weight: 500; "
            "  border: 1px solid #1E3A5F; border-bottom: none; border-radius: 0px; "
            "  padding: 6px 14px; margin-right: 2px; min-width: 90px; max-width: 210px; "
            "}"
            "QTabBar::tab:selected { "
            "  background: #162E4D; color: #FFFFFF; font-weight: 700; "
            "  border-top: 2px solid #5C8EC4; border-left: 1px solid #2A4A73; "
            "  border-right: 1px solid #2A4A73; border-bottom: 1px solid #162E4D; "
            "}"
            "QTabBar::tab:hover:!selected { background: #1E3A5F; color: #FFFFFF; }"
        );
    }
    return QStringLiteral(
        "QTabWidget { background: #FFFFFF; border: none; }"
        "QTabWidget::pane { border: none; border-top: 1px solid #CBD5E1; margin: 0px; padding: 0px; background: #FFFFFF; }"
        "QTabWidget::tab-bar { alignment: left; left: 0px; top: 0px; background: #F1F5F9; }"
        "QTabBar { background: #F1F5F9; color: #0F172A; }"
        "QTabBar::tab { margin-top: 0px; margin-bottom: 0px; "
        "  background: #E2E8F0; color: #0F172A; font-size: 12px; font-weight: 500; "
        "  border: 1px solid #CBD5E1; border-bottom: none; border-radius: 0px; "
        "  padding: 6px 14px; margin-right: 2px; min-width: 90px; max-width: 210px; "
        "}"
        "QTabBar::tab:selected { "
        "  background: #FFFFFF; color: #0B192C; font-weight: 700; "
        "  border-top: 2px solid #102542; border-left: 1px solid #CBD5E1; "
        "  border-right: 1px solid #CBD5E1; border-bottom: 1px solid #FFFFFF; "
        "}"
        "QTabBar::tab:hover:!selected { background: #F8FAFC; color: #0B192C; }"
    );
}

void applyChrome(const ChromeWidgets &chrome, Mode mode) {
    const bool dark = isDarkActive(mode);

    if (chrome.centralHost) {
        chrome.centralHost->setStyleSheet(dark ? "background: #0B192C;" : "background: #FFFFFF;");
    }
    if (chrome.urlBand) {
        chrome.urlBand->setStyleSheet(dark
            ? "background: #0B192C; border-bottom: 1px solid #1E3A5F;"
            : "background: #FFFFFF; border-bottom: 1px solid #CBD5E1;");
    }
    if (chrome.addressBar) {
        chrome.addressBar->setStyleSheet(dark
            ? "QLineEdit { background: #102542; color: #F8FAFC; border: 1px solid #2A4A73; "
              "border-radius: 0px; padding: 2px 8px; font-size: 13px; "
              "selection-background-color: #2F66A3; selection-color: #FFFFFF; }"
              "QLineEdit:focus { border-color: #5C8EC4; }"
            : "QLineEdit { background: #FFFFFF; color: #0F172A; border: 1px solid #94A3B8; "
              "border-radius: 0px; padding: 2px 8px; font-size: 13px; "
              "selection-background-color: #102542; selection-color: #FFFFFF; }"
              "QLineEdit:focus { border-color: #102542; }");
    }
    if (chrome.actionBar) {
        chrome.actionBar->setStyleSheet(dark
            ? "background: #102542; border-bottom: 1px solid #1E3A5F;"
            : "background: #F8FAFC; border-bottom: 1px solid #CBD5E1;");
    }

    const QString btnStyle = dark
        ? QStringLiteral(
              "QToolButton { "
              "  background: #162E4D; color: #F8FAFC; font-size: 10px; font-weight: 600; "
              "  border: 1px solid #2A4A73; border-radius: 0px; padding: 2px 6px; "
              "}"
              "QToolButton:hover { background: #1E3A5F; border-color: #5C8EC4; }")
        : QStringLiteral(
              "QToolButton { "
              "  background: #FFFFFF; color: #0F172A; font-size: 10px; font-weight: 600; "
              "  border: 1px solid #CBD5E1; border-radius: 0px; padding: 2px 6px; "
              "}"
              "QToolButton:hover { background: #E2E8F0; border-color: #102542; }");

    for (QToolButton *btn : chrome.actionButtons) {
        if (btn) {
            btn->setStyleSheet(btnStyle);
        }
    }

    if (chrome.bookmarksBar) {
        chrome.bookmarksBar->setStyleSheet(bookmarksBarStyleSheet(dark));
    }
    if (chrome.tabs) {
        chrome.tabs->setStyleSheet(tabWidgetStyleSheet(dark));
    }
    if (chrome.loadBar) {
        chrome.loadBar->setStyleSheet(dark
            ? "QProgressBar { border: none; background: #102542; }"
              "QProgressBar::chunk { background: #5C8EC4; }"
            : "QProgressBar { border: none; background: #E2E8F0; }"
              "QProgressBar::chunk { background: #102542; }");
    }
}

} // namespace Theme
