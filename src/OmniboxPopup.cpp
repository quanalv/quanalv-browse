#include "OmniboxPopup.h"
#include "BookmarkStore.h"
#include "HistoryStore.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QSet>
#include <QTimer>

OmniboxPopup::OmniboxPopup(QLineEdit *addressBar,
                           BookmarkStore *bookmarks,
                           HistoryStore *history,
                           QWidget *parent)
    : QListWidget(parent),
      m_addressBar(addressBar),
      m_bookmarks(bookmarks),
      m_history(history) {
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFocusPolicy(Qt::NoFocus);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setUniformItemSizes(true);

    setStyleSheet(QStringLiteral(
        "QListWidget { background: #FFFFFF; color: #0F172A; border: 1px solid #CBD5E1; "
        "border-radius: 0px; outline: none; padding: 0px; font-size: 13px; }"
        "QListWidget::item { padding: 7px 10px; border-radius: 0px; border-bottom: 1px solid #F1F5F9; }"
        "QListWidget::item:hover { background: #F1F5F9; color: #0F172A; }"
        "QListWidget::item:selected { background: #102542; color: #FFFFFF; }"
    ));

    if (m_addressBar) {
        m_addressBar->installEventFilter(this);
        connect(m_addressBar, &QLineEdit::textEdited,
                this, &OmniboxPopup::updateSuggestions);
        m_hostWindow = m_addressBar->window();
        if (m_hostWindow) {
            m_hostWindow->installEventFilter(this);
        }
    }

    connect(this, &QListWidget::itemPressed, this, &OmniboxPopup::activateItem);

    hide();
}

OmniboxPopup::~OmniboxPopup() {
    if (m_addressBar) {
        m_addressBar->removeEventFilter(this);
    }
    if (m_hostWindow) {
        m_hostWindow->removeEventFilter(this);
    }
}

void OmniboxPopup::updateSuggestions(const QString &query) {
    const QString needle = query.trimmed();
    if (needle.isEmpty()) {
        clear();
        hide();
        return;
    }

    clear();
    QSet<QString> seenUrls;

    auto tryAdd = [this, &needle, &seenUrls](const QString &title,
                                             const QUrl &url,
                                             const QString &tag) {
        if (count() >= kMaxResults || !url.isValid() || url.isEmpty()) {
            return;
        }
        const QString urlStr = url.toString();
        const QString normalized = urlStr.toLower();
        if (seenUrls.contains(normalized)) {
            return;
        }
        const bool matchTitle = title.contains(needle, Qt::CaseInsensitive);
        const bool matchUrl = urlStr.contains(needle, Qt::CaseInsensitive);
        if (!matchTitle && !matchUrl) {
            return;
        }

        seenUrls.insert(normalized);
        const QString cleanTitle = title.trimmed().isEmpty() ? url.host() : title.trimmed();
        const QString display = QStringLiteral("[%1] %2  —  %3")
            .arg(tag, cleanTitle.left(48), urlStr);
        auto *item = new QListWidgetItem(display, this);
        item->setData(Qt::UserRole, url);
        item->setToolTip(urlStr);
    };

    if (m_bookmarks) {
        for (const BookmarkItem &bm : m_bookmarks->all()) {
            if (count() >= kMaxResults) {
                break;
            }
            tryAdd(bm.title, bm.url, QStringLiteral("Bookmark"));
        }
    }

    if (m_history && count() < kMaxResults) {
        for (const HistoryItem &hist : m_history->recent(200)) {
            if (count() >= kMaxResults) {
                break;
            }
            tryAdd(hist.title, hist.url, QStringLiteral("History"));
        }
    }

    if (count() == 0) {
        hide();
        return;
    }

    setCurrentRow(-1);
    repositionAndShow();
}

void OmniboxPopup::repositionAndShow() {
    if (!m_addressBar || !m_addressBar->isVisible() || count() == 0) {
        hide();
        return;
    }

    const int rowH = sizeHintForRow(0) > 0 ? sizeHintForRow(0) : 32;
    const int totalH = rowH * count() + 2;
    setFixedWidth(m_addressBar->width());
    setFixedHeight(totalH);

    const QPoint below = m_addressBar->mapToGlobal(QPoint(0, m_addressBar->height()));
    move(below);
    show();
    raise();
}

void OmniboxPopup::activateItem(QListWidgetItem *item) {
    if (!item) {
        return;
    }
    const QUrl url = item->data(Qt::UserRole).toUrl();
    hide();
    if (url.isValid() && !url.isEmpty()) {
        if (m_addressBar) {
            m_addressBar->setText(url.toString());
        }
        emit urlSelected(url);
    }
}

bool OmniboxPopup::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_hostWindow) {
        if (isVisible() &&
            (event->type() == QEvent::Move ||
             event->type() == QEvent::Resize ||
             event->type() == QEvent::WindowDeactivate)) {
            hide();
        }
        return QListWidget::eventFilter(watched, event);
    }

    if (watched == m_addressBar) {
        if (event->type() == QEvent::FocusOut) {
            QTimer::singleShot(120, this, [this]() {
                if (m_addressBar && !m_addressBar->hasFocus()) {
                    hide();
                }
            });
            return false;
        }

        if (event->type() == QEvent::KeyPress && isVisible()) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            const int key = keyEvent->key();
            if (key == Qt::Key_Down) {
                const int next = (currentRow() + 1) % count();
                setCurrentRow(next);
                return true;
            }
            if (key == Qt::Key_Up) {
                const int prev = currentRow() <= 0 ? (count() - 1) : (currentRow() - 1);
                setCurrentRow(prev);
                return true;
            }
            if (key == Qt::Key_Escape) {
                hide();
                return true;
            }
            if (key == Qt::Key_Return || key == Qt::Key_Enter) {
                if (currentRow() >= 0) {
                    activateItem(currentItem());
                    return true;
                }
                hide();
                return false;
            }
        }
    }

    return QListWidget::eventFilter(watched, event);
}
