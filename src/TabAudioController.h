#pragma once

class QTabWidget;
class QWebEngineView;

// Displays a clickable audio/mute indicator on each tab's left side using
// ToolbarPolish::audioIcon(bool muted), wired to recentlyAudibleChanged and setAudioMuted.
namespace TabAudioController {

void attach(QTabWidget *tabs, QWebEngineView *view);

} // namespace TabAudioController
