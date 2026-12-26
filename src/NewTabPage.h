#pragma once

#include <QUrl>

// Helpers for the built-in Light Mode New Tab page embedded via Qt Resources (.qrc).
namespace NewTabPage {

// Returns the portable qrc:/ URL for the embedded New Tab HTML page.
QUrl url();

// Returns true when candidate points to the internal New Tab page.
bool isNewTabUrl(const QUrl &candidate);

} // namespace NewTabPage
