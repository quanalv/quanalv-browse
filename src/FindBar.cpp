#include "FindBar.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <algorithm>
#include <cmath>

FindBar::FindBar(ViewProvider viewProvider, QWidget *parent)
    : QWidget(parent), m_viewProvider(std::move(viewProvider)) {
    setObjectName(QStringLiteral("FindBar"));
    setStyleSheet(QStringLiteral(
        "QWidget#FindBar { background: #F8F9FA; border-top: 1px solid #E5E7EB; }"
        "QLineEdit { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; "
        "border-radius: 4px; padding: 4px 8px; min-width: 240px; }"
        "QLineEdit:focus { border: 1px solid #2563EB; }"
        "QPushButton { background: #FFFFFF; color: #1F2937; border: 1px solid #E5E7EB; "
        "border-radius: 4px; padding: 4px 10px; font-weight: 500; }"
        "QPushButton:hover { background: #F3F4F6; }"
        "QPushButton:pressed { background: #E5E7EB; }"
    ));

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(6);

    m_input = new QLineEdit(this);
    m_input->setPlaceholderText(QStringLiteral("Find in page..."));

    m_prevBtn = new QPushButton(QStringLiteral("Previous"), this);
    m_nextBtn = new QPushButton(QStringLiteral("Next"), this);
    m_closeBtn = new QPushButton(QStringLiteral("Close"), this);

    layout->addWidget(m_input);
    layout->addWidget(m_prevBtn);
    layout->addWidget(m_nextBtn);
    layout->addStretch(1);
    layout->addWidget(m_closeBtn);

    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (text.isEmpty()) {
            clearHighlights(m_viewProvider ? m_viewProvider() : nullptr);
            return;
        }
        runFind(false);
    });
    connect(m_input, &QLineEdit::returnPressed, this, [this]() {
        runFind(false);
    });
    connect(m_prevBtn, &QPushButton::clicked, this, [this]() {
        runFind(true);
    });
    connect(m_nextBtn, &QPushButton::clicked, this, [this]() {
        runFind(false);
    });
    connect(m_closeBtn, &QPushButton::clicked, this, &FindBar::closeAndClear);

    auto *escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escShortcut, &QShortcut::activated, this, &FindBar::closeAndClear);

    auto *shiftEnter = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Return), m_input);
    shiftEnter->setContext(Qt::WidgetShortcut);
    connect(shiftEnter, &QShortcut::activated, this, [this]() {
        runFind(true);
    });

    hide();
}

void FindBar::openAndFocus() {
    show();
    m_input->setFocus(Qt::ShortcutFocusReason);
    m_input->selectAll();
    if (!m_input->text().isEmpty()) {
        runFind(false);
    }
}

void FindBar::closeAndClear() {
    clearHighlights(m_lastView);
    if (m_viewProvider) {
        auto *view = m_viewProvider();
        clearHighlights(view);
        if (view) {
            view->setFocus();
        }
    }
    m_lastView = nullptr;
    hide();
}

void FindBar::onActiveViewChanged() {
    if (!isVisible()) {
        return;
    }
    QWebEngineView *view = m_viewProvider ? m_viewProvider() : nullptr;
    if (m_lastView && m_lastView != view) {
        clearHighlights(m_lastView);
    }
    m_lastView = view;
    if (view && !m_input->text().isEmpty()) {
        runFind(false);
    }
}

void FindBar::runFind(bool backward) {
    if (!m_viewProvider) {
        return;
    }
    QWebEngineView *view = m_viewProvider();
    if (!view) {
        return;
    }
    m_lastView = view;
    const QString query = m_input->text();
    if (query.isEmpty()) {
        clearHighlights(view);
        return;
    }
    QWebEnginePage::FindFlags flags;
    if (backward) {
        flags |= QWebEnginePage::FindBackward;
    }
    view->findText(query, flags);
}

void FindBar::clearHighlights(QWebEngineView *view) {
    if (view) {
        view->findText(QString());
    }
}

qreal FindBar::adjustZoom(QWebEngineView *view, qreal delta) {
    if (!view) {
        return 1.0;
    }
    const qreal raw = view->zoomFactor() + delta;
    const qreal rounded = std::round(raw * 100.0) / 100.0;
    const qreal clamped = std::clamp(rounded, kMinZoom, kMaxZoom);
    view->setZoomFactor(clamped);
    return clamped;
}

void FindBar::resetZoom(QWebEngineView *view) {
    if (view) {
        view->setZoomFactor(1.0);
    }
}

void FindBar::showZoomIndicator(QWidget *host, int deltaPercent, int currentPercent, bool isReset) {
    if (!host) {
        return;
    }
    if (!m_zoomToast) {
        m_zoomToast = new QLabel(host, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        m_zoomToast->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_zoomToast->setAttribute(Qt::WA_ShowWithoutActivating);
        m_zoomToast->setAlignment(Qt::AlignCenter);
        m_zoomToast->setStyleSheet(QStringLiteral(
            "QLabel { background: #000000; color: #FFFFFF; border: 1px solid #374151; "
            "border-radius: 6px; padding: 8px 14px; font-size: 13px; font-weight: 700; }"
        ));
    }
    if (!m_zoomHideTimer) {
        m_zoomHideTimer = new QTimer(this);
        m_zoomHideTimer->setSingleShot(true);
        connect(m_zoomHideTimer, &QTimer::timeout, this, [this]() {
            if (m_zoomToast) {
                m_zoomToast->hide();
            }
        });
    }

    QString text;
    if (isReset) {
        text = QStringLiteral("Zoom reset  •  %1%").arg(currentPercent);
    } else if (deltaPercent > 0) {
        text = QStringLiteral("Zoom +%1%  •  %2%").arg(deltaPercent).arg(currentPercent);
    } else if (deltaPercent < 0) {
        text = QStringLiteral("Zoom %1%  •  %2%").arg(deltaPercent).arg(currentPercent);
    } else {
        const QString limit = currentPercent >= static_cast<int>(kMaxZoom * 100)
            ? QStringLiteral("max")
            : QStringLiteral("min");
        text = QStringLiteral("Zoom %1  •  %2%").arg(limit).arg(currentPercent);
    }

    m_zoomToast->setText(text);
    m_zoomToast->adjustSize();

    const int margin = 16;
    const int topOffset = 112;
    const QPoint localPos(
        std::max(margin, host->width() - m_zoomToast->width() - margin),
        topOffset
    );
    m_zoomToast->move(host->mapToGlobal(localPos));
    m_zoomToast->show();
    m_zoomToast->raise();
    m_zoomHideTimer->start(1800);
}

void FindBar::installShortcuts(QWidget *host, FindBar *findBar, ViewProvider viewProvider) {
    if (!host || !findBar || !viewProvider) {
        return;
    }

    auto *findShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), host);
    connect(findShortcut, &QShortcut::activated, findBar, &FindBar::openAndFocus);

    auto *escGlobal = new QShortcut(QKeySequence(Qt::Key_Escape), host);
    connect(escGlobal, &QShortcut::activated, findBar, [findBar]() {
        if (findBar->isVisible()) {
            findBar->closeAndClear();
        }
    });

    auto applyZoom = [host, findBar, viewProvider](qreal delta) {
        QWebEngineView *view = viewProvider();
        if (!view) {
            return;
        }
        const int beforePct = static_cast<int>(std::round(view->zoomFactor() * 100.0));
        const qreal after = adjustZoom(view, delta);
        const int afterPct = static_cast<int>(std::round(after * 100.0));
        findBar->showZoomIndicator(host, afterPct - beforePct, afterPct, false);
    };

    auto *zoomInEqual = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Equal), host);
    connect(zoomInEqual, &QShortcut::activated, host, [applyZoom]() {
        applyZoom(kZoomStep);
    });

    auto *zoomInPlus = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Plus), host);
    connect(zoomInPlus, &QShortcut::activated, host, [applyZoom]() {
        applyZoom(kZoomStep);
    });

    auto *zoomOut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Minus), host);
    connect(zoomOut, &QShortcut::activated, host, [applyZoom]() {
        applyZoom(-kZoomStep);
    });

    auto *zoomReset = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), host);
    connect(zoomReset, &QShortcut::activated, host, [host, findBar, viewProvider]() {
        QWebEngineView *view = viewProvider();
        if (!view) {
            return;
        }
        resetZoom(view);
        findBar->showZoomIndicator(host, 0, 100, true);
    });
}
