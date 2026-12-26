#include "Theme.h"

namespace Theme {

QString toolbarStyleSheet() {
    return QStringLiteral(
        "QToolBar { background: #F8F9FA; spacing: 6px; padding: 6px 8px; "
        "border: none; border-bottom: 1px solid #E5E7EB; }"
        "QToolButton { color: #1F2937; background: transparent; padding: 5px 9px; "
        "border-radius: 6px; font-weight: 500; }"
        "QToolButton:hover { background: #F3F4F6; }"
        "QToolButton:pressed { background: #E5E7EB; }"
        "QToolButton:disabled { color: #9CA3AF; }"
        "QLineEdit { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; "
        "border-radius: 8px; padding: 6px 10px; selection-background-color: #DBEAFE; "
        "selection-color: #1F2937; }"
        "QLineEdit:focus { border: 1px solid #2563EB; }"
    );
}

QString bookmarksBarStyleSheet() {
    return QStringLiteral(
        "QToolBar { background: #FFFFFF; spacing: 4px; padding: 4px 8px; "
        "border: none; border-bottom: 1px solid #E5E7EB; }"
        "QToolButton { color: #374151; background: transparent; padding: 3px 8px; "
        "border-radius: 6px; font-size: 12px; }"
        "QToolButton:hover { background: #F3F4F6; color: #1F2937; }"
    );
}

QString tabWidgetStyleSheet() {
    return QStringLiteral(
        "QTabWidget::pane { border: none; background: #F8F9FA; }"
        "QTabBar { background: #F3F4F6; border-bottom: 1px solid #E5E7EB; }"
        "QTabBar::tab { background: transparent; color: #4B5563; padding: 7px 14px; "
        "margin: 3px 2px 0 2px; border: 1px solid transparent; "
        "border-top-left-radius: 8px; border-top-right-radius: 8px; }"
        "QTabBar::tab:hover { background: #E5E7EB; color: #1F2937; }"
        "QTabBar::tab:selected { background: #FFFFFF; color: #1F2937; "
        "border: 1px solid #E5E7EB; border-bottom-color: #FFFFFF; font-weight: 600; }"
    );
}

} // namespace Theme
