#include "WebContextMenu.h"
#include "ViewSourceHelper.h"

#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QMenu>
#include <QPointer>
#include <QWebEngineContextMenuRequest>
#include <QWebEnginePage>
#include <QWebEngineView>

namespace WebContextMenu {

void attach(QWebEngineView *view,
            OpenTabFn openInNewTab,
            OpenDevToolsFn openDevTools) {
    if (!view) {
        return;
    }

    view->setContextMenuPolicy(Qt::CustomContextMenu);

    QPointer<QWebEngineView> safeView(view);
    QObject::connect(view, &QWidget::customContextMenuRequested, view,
                     [safeView,
                      openInNewTab = std::move(openInNewTab),
                      openDevTools = std::move(openDevTools)](const QPoint &pos) {
        if (!safeView || !safeView->page()) {
            return;
        }

        const QWebEngineContextMenuRequest *req = safeView->lastContextMenuRequest();
        if (!req) {
            return;
        }

        QMenu menu(safeView);
        menu.setStyleSheet(QStringLiteral(
            "QMenu { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; padding: 4px; }"
            "QMenu::item { padding: 6px 18px; border-radius: 4px; }"
            "QMenu::item:selected { background: #F3F4F6; color: #1F2937; }"
            "QMenu::item:disabled { color: #9CA3AF; }"
            "QMenu::separator { height: 1px; background: #E5E7EB; margin: 4px 8px; }"
        ));

        bool hasSection = false;

        // Spellcheck suggestions when right-clicking a misspelled word
        if (!req->misspelledWord().isEmpty()) {
            const QStringList suggestions = req->spellCheckerSuggestions();
            if (suggestions.isEmpty()) {
                QAction *noSug = menu.addAction(QStringLiteral("No spelling suggestions"));
                noSug->setEnabled(false);
            } else {
                const int limit = qMin(suggestions.size(), 5);
                for (int i = 0; i < limit; ++i) {
                    const QString word = suggestions.at(i);
                    QAction *sugAct = menu.addAction(word);
                    QFont boldFont = sugAct->font();
                    boldFont.setBold(true);
                    sugAct->setFont(boldFont);
                    QObject::connect(sugAct, &QAction::triggered, safeView, [safeView, word]() {
                        if (safeView && safeView->page()) {
                            safeView->page()->replaceMisspelledWord(word);
                        }
                    });
                }
            }
            hasSection = true;
        }

        // Link actions
        const QUrl linkUrl = req->linkUrl();
        if (linkUrl.isValid() && !linkUrl.isEmpty()) {
            if (hasSection) {
                menu.addSeparator();
            }
            QAction *openLinkAct = menu.addAction(QStringLiteral("Open link in new tab"));
            QObject::connect(openLinkAct, &QAction::triggered, safeView, [openInNewTab, linkUrl]() {
                if (openInNewTab) {
                    openInNewTab(linkUrl);
                }
            });

            QAction *copyLinkAct = menu.addAction(QStringLiteral("Copy link address"));
            QObject::connect(copyLinkAct, &QAction::triggered, safeView, [linkUrl]() {
                if (QClipboard *cb = QGuiApplication::clipboard()) {
                    cb->setText(linkUrl.toString());
                }
            });

            QAction *saveLinkAct = menu.addAction(QStringLiteral("Save link as..."));
            QObject::connect(saveLinkAct, &QAction::triggered, safeView, [safeView]() {
                if (safeView) {
                    safeView->triggerPageAction(QWebEnginePage::DownloadLinkToDisk);
                }
            });
            hasSection = true;
        }

        // Image actions
        const bool isImage =
            req->mediaType() == QWebEngineContextMenuRequest::MediaTypeImage &&
            req->mediaUrl().isValid() && !req->mediaUrl().isEmpty();
        if (isImage) {
            if (hasSection) {
                menu.addSeparator();
            }
            const QUrl mediaUrl = req->mediaUrl();
            QAction *openImgAct = menu.addAction(QStringLiteral("Open image in new tab"));
            QObject::connect(openImgAct, &QAction::triggered, safeView, [openInNewTab, mediaUrl]() {
                if (openInNewTab) {
                    openInNewTab(mediaUrl);
                }
            });

            QAction *saveImgAct = menu.addAction(QStringLiteral("Save image as..."));
            QObject::connect(saveImgAct, &QAction::triggered, safeView, [safeView]() {
                if (safeView) {
                    safeView->triggerPageAction(QWebEnginePage::DownloadImageToDisk);
                }
            });

            QAction *copyImgAct = menu.addAction(QStringLiteral("Copy image address"));
            QObject::connect(copyImgAct, &QAction::triggered, safeView, [mediaUrl]() {
                if (QClipboard *cb = QGuiApplication::clipboard()) {
                    cb->setText(mediaUrl.toString());
                }
            });
            hasSection = true;
        }

        // Copy / Paste actions
        const bool hasSelection = !req->selectedText().isEmpty();
        const bool isEditable = req->isContentEditable();
        if (hasSelection || isEditable) {
            if (hasSection) {
                menu.addSeparator();
            }
            if (hasSelection) {
                QAction *copyAct = menu.addAction(QStringLiteral("Copy"));
                QObject::connect(copyAct, &QAction::triggered, safeView, [safeView]() {
                    if (safeView) {
                        safeView->triggerPageAction(QWebEnginePage::Copy);
                    }
                });
            }
            if (isEditable) {
                QAction *pasteAct = menu.addAction(QStringLiteral("Paste"));
                QObject::connect(pasteAct, &QAction::triggered, safeView, [safeView]() {
                    if (safeView) {
                        safeView->triggerPageAction(QWebEnginePage::Paste);
                    }
                });
            }
            hasSection = true;
        }

        // Page navigation fallback when clicking blank page area
        if (!hasSection) {
            QAction *backAct = menu.addAction(QStringLiteral("Back"));
            backAct->setEnabled(safeView->pageAction(QWebEnginePage::Back)->isEnabled());
            QObject::connect(backAct, &QAction::triggered, safeView, &QWebEngineView::back);

            QAction *fwdAct = menu.addAction(QStringLiteral("Forward"));
            fwdAct->setEnabled(safeView->pageAction(QWebEnginePage::Forward)->isEnabled());
            QObject::connect(fwdAct, &QAction::triggered, safeView, &QWebEngineView::forward);

            QAction *reloadAct = menu.addAction(QStringLiteral("Reload"));
            QObject::connect(reloadAct, &QAction::triggered, safeView, &QWebEngineView::reload);
            hasSection = true;
        }

        // Always provide View page source (Ctrl+U) and Inspect element -> F12 DevTools
        if (hasSection) {
            menu.addSeparator();
        }
        const QUrl srcUrl = ViewSourceHelper::viewSourceUrl(safeView->url());
        if (srcUrl.isValid() && !srcUrl.isEmpty() && openInNewTab) {
            QAction *viewSrcAct = menu.addAction(QStringLiteral("View page source (Ctrl+U)"));
            QObject::connect(viewSrcAct, &QAction::triggered, safeView, [openInNewTab, srcUrl]() {
                openInNewTab(srcUrl);
            });
        }
        QAction *inspectAct = menu.addAction(QStringLiteral("Inspect element"));
        QObject::connect(inspectAct, &QAction::triggered, safeView, [safeView, openDevTools]() {
            if (openDevTools) {
                openDevTools();
            }
            if (safeView) {
                safeView->triggerPageAction(QWebEnginePage::InspectElement);
            }
        });

        menu.exec(safeView->mapToGlobal(pos));
    });
}

} // namespace WebContextMenu
