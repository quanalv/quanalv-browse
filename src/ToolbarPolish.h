#pragma once

#include <QIcon>
#include <QString>
#include <QUrl>

class ToolbarPolish {
public:
    static QIcon securityIcon(const QUrl &url);
    static QString securityTooltip(const QUrl &url);
    static QIcon audioIcon(bool muted);
    static QIcon navArrowIcon(bool forward);
    static QIcon actionIcon(const QString &kind);
};