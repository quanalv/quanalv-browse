#pragma once

class QWebEnginePage;
class QWebEngineView;

// Handles QWebEnginePage::certificateError (deferred Light Mode 0px warning
// with safe default reject) and HTTP / proxy authentication dialogs.
namespace SecurityPrompts {

void attach(QWebEngineView *view, QWebEnginePage *page);

} // namespace SecurityPrompts
