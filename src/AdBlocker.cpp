#include "AdBlocker.h"

#include <QDir>
#include <QFile>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointer>
#include <QPolygonF>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QToolButton>
#include <QUrl>

AdBlocker::AdBlocker(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent) {
    m_enabled.store(
        QSettings().value(QStringLiteral("privacy/adBlockerEnabled"), true).toBool(),
        std::memory_order_relaxed
    );
    loadDefaultDomains();
    ensureCustomListFile();
    reloadCustomList();
}

void AdBlocker::loadDefaultDomains() {
    QWriteLocker locker(&m_lock);
    static const char *kDefaultDomains[] = {
        "doubleclick.net",
        "googlesyndication.com",
        "googleadservices.com",
        "google-analytics.com",
        "googletagmanager.com",
        "googletagservices.com",
        "adservice.google.com",
        "pagead2.googlesyndication.com",
        "tpc.googlesyndication.com",
        "amazon-adsystem.com",
        "adnxs.com",
        "adsrvr.org",
        "taboola.com",
        "outbrain.com",
        "criteo.com",
        "criteo.net",
        "pubmatic.com",
        "rubiconproject.com",
        "openx.net",
        "casalemedia.com",
        "indexww.com",
        "scorecardresearch.com",
        "quantserve.com",
        "hotjar.com",
        "mixpanel.com",
        "segment.io",
        "amplitude.com",
        "bat.bing.com",
        "ads.twitter.com",
        "analytics.twitter.com",
        "analytics.tiktok.com",
        "ads.linkedin.com",
        "px.ads.linkedin.com",
        "zedo.com",
        "popads.net",
        "popcash.net",
        "propellerads.com",
        "exoclick.com",
        "mgid.com",
        "revcontent.com",
        "demdex.net",
        "krxd.net",
        "moatads.com",
        "doubleverify.com",
        "adsafeprotected.com",
        "adroll.com",
        "advertising.com",
        "media.net",
        "bidswitch.net",
        "smartadserver.com",
        "yieldmo.com",
        "sharethrough.com",
        "3lift.com",
        "teads.tv",
        "chartbeat.com",
        "newrelic.com",
        "nr-data.net",
        "omtrdc.net",
        "2o7.net",
        "adform.net"
    };
    for (const char *domain : kDefaultDomains) {
        m_blockedDomains.insert(QString::fromLatin1(domain));
    }
}

QString AdBlocker::customListPath() const {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dataDir);
    return QDir(dataDir).filePath(QStringLiteral("adblock-list.txt"));
}

void AdBlocker::ensureCustomListFile() const {
    const QString path = customListPath();
    if (QFile::exists(path)) {
        return;
    }
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "# Quanalv Browse custom Ad & Tracker Blocker domain list\n"
            << "# Add one domain per line (e.g. ads.example.com). Lines starting with # are ignored.\n";
    }
}

void AdBlocker::reloadCustomList() {
    QFile file(customListPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QSet<QString> customDomains;
    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed().toLower();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char('!'))) {
            continue;
        }
        // Support simple "||domain^" EasyList-style entries too
        if (line.startsWith(QStringLiteral("||"))) {
            line.remove(0, 2);
        }
        if (line.endsWith(QLatin1Char('^'))) {
            line.chop(1);
        }
        if (!line.isEmpty() && !line.contains(QLatin1Char('/')) && line.contains(QLatin1Char('.'))) {
            customDomains.insert(line);
        }
    }

    if (!customDomains.isEmpty()) {
        QWriteLocker locker(&m_lock);
        m_blockedDomains.unite(customDomains);
    }
}

bool AdBlocker::shouldBlockHost(const QString &host) const {
    if (host.isEmpty()) {
        return false;
    }
    QReadLocker locker(&m_lock);
    if (m_blockedDomains.contains(host)) {
        return true;
    }
    int dot = host.indexOf(QLatin1Char('.'));
    while (dot >= 0 && dot + 1 < host.size()) {
        const QString parentDomain = host.mid(dot + 1);
        if (m_blockedDomains.contains(parentDomain)) {
            return true;
        }
        dot = host.indexOf(QLatin1Char('.'), dot + 1);
    }
    return false;
}

void AdBlocker::interceptRequest(QWebEngineUrlRequestInfo &info) {
    if (!m_enabled.load(std::memory_order_relaxed)) {
        return;
    }

    // Never block direct main-frame navigations initiated by the user.
    if (info.resourceType() == QWebEngineUrlRequestInfo::ResourceTypeMainFrame) {
        return;
    }

    const QUrl url = info.requestUrl();
    const QString scheme = url.scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https")) {
        return;
    }

    const QString host = url.host().toLower();
    if (shouldBlockHost(host)) {
        info.block(true);
        const qint64 nextCount = m_blockedCount.fetch_add(1, std::memory_order_relaxed) + 1;
        emit blockedCountChanged(nextCount);
    }
}

void AdBlocker::setEnabled(bool enabled) {
    const bool prev = m_enabled.exchange(enabled, std::memory_order_relaxed);
    if (prev == enabled) {
        return;
    }
    QSettings store;
    store.setValue(QStringLiteral("privacy/adBlockerEnabled"), enabled);
    store.sync();
    emit enabledChanged(enabled);
}

QIcon AdBlocker::shieldIcon(bool enabled) {
    QPixmap px(18, 18);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient plate(1, 1, 1, 17);
    plate.setColorAt(0.0, QColor("#F5F8FC"));
    plate.setColorAt(0.55, QColor("#D5E1EE"));
    plate.setColorAt(1.0, QColor("#AEC1D6"));
    p.setBrush(plate);
    p.setPen(QPen(QColor("#3E546E"), 1.0));
    p.drawRect(QRectF(1.5, 1.5, 15, 15));

    p.setPen(QPen(QColor("#FFFFFF"), 0.8));
    p.drawLine(QPointF(2.5, 2.5), QPointF(15.5, 2.5));

    QPolygonF shield;
    shield << QPointF(9.0, 3.3)
           << QPointF(13.6, 5.0)
           << QPointF(13.1, 10.0)
           << QPointF(9.0, 14.5)
           << QPointF(4.9, 10.0)
           << QPointF(4.4, 5.0);

    if (enabled) {
        QLinearGradient sg(9, 3.3, 9, 14.5);
        sg.setColorAt(0.0, QColor("#3B82F6"));
        sg.setColorAt(1.0, QColor("#102542"));
        p.setBrush(sg);
        p.setPen(QPen(QColor("#0B192C"), 0.9));
        p.drawPolygon(shield);

        p.setPen(QPen(QColor("#FFFFFF"), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(6.8, 9.0), QPointF(8.4, 10.6));
        p.drawLine(QPointF(8.4, 10.6), QPointF(11.3, 7.2));
    } else {
        p.setBrush(QColor("#CBD5E1"));
        p.setPen(QPen(QColor("#64748B"), 0.9));
        p.drawPolygon(shield);

        p.setPen(QPen(QColor("#475569"), 1.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(7.0, 7.2), QPointF(11.0, 11.2));
        p.drawLine(QPointF(11.0, 7.2), QPointF(7.0, 11.2));
    }

    return QIcon(px);
}

QToolButton *AdBlocker::createToolbarButton(QWidget *parent) {
    auto *btn = new QToolButton(parent);
    btn->setIconSize(QSize(16, 16));

    QPointer<QToolButton> safeBtn(btn);
    auto refreshBtn = [this, safeBtn]() {
        if (!safeBtn) {
            return;
        }
        const bool on = isEnabled();
        const qint64 count = blockedCount();
        safeBtn->setIcon(shieldIcon(on));
        safeBtn->setText(on ? QStringLiteral("Shield") : QStringLiteral("Shield Off"));
        safeBtn->setToolTip(
            on
                ? QStringLiteral("Ad & Tracker Blocker: ON (%1 blocked)\nClick to disable").arg(count)
                : QStringLiteral("Ad & Tracker Blocker: OFF (%1 blocked)\nClick to enable").arg(count)
        );
    };

    refreshBtn();

    connect(btn, &QToolButton::clicked, this, [this]() {
        setEnabled(!isEnabled());
    });
    connect(this, &AdBlocker::enabledChanged, btn, [refreshBtn](bool) {
        refreshBtn();
    });
    // QueuedConnection because blockedCountChanged is emitted from Chromium's IO thread.
    connect(this, &AdBlocker::blockedCountChanged, btn, [refreshBtn](qint64) {
        refreshBtn();
    }, Qt::QueuedConnection);

    return btn;
}
