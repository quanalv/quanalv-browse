#include "ToolbarPolish.h"

#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QRectF>

QIcon ToolbarPolish::securityIcon(const QUrl &url) {
    QPixmap px(16, 16);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, false);

    const QString scheme = url.scheme().toLower();
    if (scheme == "https") {
        p.setPen(QPen(QColor("#5C4810"), 1));
        p.drawRect(QRect(5, 2, 5, 5));

        QLinearGradient body(3, 6, 3, 14);
        body.setColorAt(0.0, QColor("#F3D97E"));
        body.setColorAt(1.0, QColor("#C59A2B"));
        p.setBrush(body);
        p.setPen(QPen(QColor("#6E5412"), 1));
        p.drawRect(QRect(3, 6, 9, 8));

        p.setPen(QColor("#4A3708"));
        p.drawPoint(7, 9);
        p.drawLine(7, 10, 7, 12);
    } else if (scheme == "qbrowse" || scheme == "about") {
        QLinearGradient plate(2, 2, 2, 14);
        plate.setColorAt(0.0, QColor("#DDE6F2"));
        plate.setColorAt(1.0, QColor("#9FB4CE"));
        p.setBrush(plate);
        p.setPen(QPen(QColor("#2A4D7A"), 1));
        p.drawRect(QRect(2, 2, 11, 11));
        p.setPen(QColor("#0B192C"));
        p.drawPoint(7, 5);
        p.drawLine(7, 7, 7, 11);
    } else {
        p.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient warn(8, 2, 8, 14);
        warn.setColorAt(0.0, QColor("#F5C451"));
        warn.setColorAt(1.0, QColor("#C97A10"));
        p.setBrush(warn);
        p.setPen(QPen(QColor("#6B3E04"), 1));
        QPolygonF tri;
        tri << QPointF(8, 2) << QPointF(14.5, 13.5) << QPointF(1.5, 13.5);
        p.drawPolygon(tri);
        p.setPen(QPen(QColor("#2B1800"), 1.3));
        p.drawLine(QPointF(8, 6), QPointF(8, 9.8));
        p.drawPoint(QPointF(8, 11.7));
    }
    return QIcon(px);
}

QString ToolbarPolish::securityTooltip(const QUrl &url) {
    const QString scheme = url.scheme().toLower();
    if (scheme == "https") {
        return QString("Encrypted connection (HTTPS) - %1").arg(url.host());
    }
    if (scheme == "qbrowse" || scheme == "about") {
        return "Local Quanalv Browse page";
    }
    return "Unencrypted HTTP connection";
}

QIcon ToolbarPolish::audioIcon(bool muted) {
    QPixmap px(16, 16);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, false);

    QLinearGradient metal(3, 3, 3, 13);
    metal.setColorAt(0.0, QColor("#E2E8F0"));
    metal.setColorAt(1.0, QColor("#64748B"));
    p.setBrush(metal);
    p.setPen(QPen(QColor("#1E293B"), 1));
    QPolygonF speaker;
    speaker << QPointF(2.5, 6) << QPointF(5.5, 6) << QPointF(9.5, 2.5)
            << QPointF(9.5, 13.5) << QPointF(5.5, 10) << QPointF(2.5, 10);
    p.drawPolygon(speaker);

    if (muted) {
        p.setPen(QPen(QColor("#991B1B"), 1.5));
        p.drawLine(11, 6, 14, 10);
        p.drawLine(14, 6, 11, 10);
    } else {
        p.setPen(QPen(QColor("#1E3A5F"), 1));
        p.drawLine(12, 6, 12, 10);
        p.drawLine(14, 4, 14, 12);
    }
    return QIcon(px);
}
QIcon ToolbarPolish::navArrowIcon(bool forward) {
    QPixmap px(18, 18);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient plate(1, 1, 1, 17);
    plate.setColorAt(0.0, QColor("#6E9FD4"));
    plate.setColorAt(0.5, QColor("#2F66A3"));
    plate.setColorAt(1.0, QColor("#1B4370"));
    p.setBrush(plate);
    p.setPen(QPen(QColor("#102542"), 1.1));
    p.drawRect(QRectF(1.5, 1.5, 15, 15));

    p.setPen(QPen(QColor("#BBD6F2"), 0.8));
    p.drawLine(QPointF(2.5, 2.5), QPointF(15.5, 2.5));

    QPolygonF arrow;
    if (forward) {
        arrow << QPointF(5, 7.2) << QPointF(9.5, 7.2) << QPointF(9.5, 4.6)
              << QPointF(14, 9) << QPointF(9.5, 13.4) << QPointF(9.5, 10.8)
              << QPointF(5, 10.8);
    } else {
        arrow << QPointF(13, 7.2) << QPointF(8.5, 7.2) << QPointF(8.5, 4.6)
              << QPointF(4, 9) << QPointF(8.5, 13.4) << QPointF(8.5, 10.8)
              << QPointF(13, 10.8);
    }
    p.setBrush(QColor("#FFFFFF"));
    p.setPen(QPen(QColor("#102542"), 0.9));
    p.drawPolygon(arrow);
    return QIcon(px);
}
QIcon ToolbarPolish::actionIcon(const QString &kind) {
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

    if (kind == "bookmarks") {
        QLinearGradient g(5, 3, 5, 14);
        g.setColorAt(0.0, QColor("#E26A5A"));
        g.setColorAt(1.0, QColor("#A63225"));
        p.setBrush(g);
        p.setPen(QPen(QColor("#5C1912"), 0.9));
        QPolygonF rib;
        rib << QPointF(5.5, 3.5) << QPointF(12.5, 3.5) << QPointF(12.5, 14.2)
            << QPointF(9, 11.4) << QPointF(5.5, 14.2);
        p.drawPolygon(rib);
    } else if (kind == "star") {
        QLinearGradient g(9, 3, 9, 15);
        g.setColorAt(0.0, QColor("#F7DF7C"));
        g.setColorAt(1.0, QColor("#C8961E"));
        p.setBrush(g);
        p.setPen(QPen(QColor("#6E4F08"), 0.9));
        QPolygonF st;
        st << QPointF(9, 3.2) << QPointF(10.7, 6.8) << QPointF(14.7, 7.3)
           << QPointF(11.8, 10.0) << QPointF(12.5, 14.0) << QPointF(9, 12.1)
           << QPointF(5.5, 14.0) << QPointF(6.2, 10.0) << QPointF(3.3, 7.3)
           << QPointF(7.3, 6.8);
        p.drawPolygon(st);
    } else if (kind == "history") {
        QLinearGradient dial(9, 3.5, 9, 14.5);
        dial.setColorAt(0.0, QColor("#FFFFFF"));
        dial.setColorAt(1.0, QColor("#DCE5F0"));
        p.setBrush(dial);
        p.setPen(QPen(QColor("#234770"), 1.2));
        p.drawEllipse(QRectF(3.8, 3.8, 10.4, 10.4));
        p.setPen(QPen(QColor("#102542"), 1.3));
        p.drawLine(QPointF(9, 9), QPointF(9, 5.7));
        p.drawLine(QPointF(9, 9), QPointF(11.6, 10.4));
    } else if (kind == "downloads") {
        QLinearGradient g(9, 3.5, 9, 12);
        g.setColorAt(0.0, QColor("#58B368"));
        g.setColorAt(1.0, QColor("#2D7A3B"));
        p.setBrush(g);
        p.setPen(QPen(QColor("#184A21"), 0.9));
        QPolygonF arr;
        arr << QPointF(7.4, 3.5) << QPointF(10.6, 3.5) << QPointF(10.6, 8.2)
            << QPointF(13.2, 8.2) << QPointF(9, 12.2) << QPointF(4.8, 8.2)
            << QPointF(7.4, 8.2);
        p.drawPolygon(arr);
        p.setPen(QPen(QColor("#1E3A5F"), 1.5));
        p.drawLine(QPointF(4.2, 13.8), QPointF(13.8, 13.8));
    } else if (kind == "newtab") {
        QLinearGradient pageGrad(4, 3.5, 4, 14.5);
        pageGrad.setColorAt(0.0, QColor("#FFFFFF"));
        pageGrad.setColorAt(1.0, QColor("#D5E2F0"));
        p.setBrush(pageGrad);
        p.setPen(QPen(QColor("#2A4D7A"), 1.0));
        p.drawRect(QRectF(4.2, 3.6, 9.6, 10.8));
        p.setPen(QPen(QColor("#1B7F4B"), 1.8));
        p.drawLine(QPointF(9, 6.2), QPointF(9, 11.8));
        p.drawLine(QPointF(6.2, 9), QPointF(11.8, 9));
    } else if (kind == "private") {
        QLinearGradient hat(9, 3.5, 9, 10);
        hat.setColorAt(0.0, QColor("#3B4E66"));
        hat.setColorAt(1.0, QColor("#102542"));
        p.setBrush(hat);
        p.setPen(QPen(QColor("#0B192C"), 0.9));
        p.drawRect(QRectF(5.5, 4.0, 7.0, 4.2));
        p.drawLine(QPointF(3.5, 8.6), QPointF(14.5, 8.6));
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(QRectF(4.6, 9.8, 3.6, 3.6));
        p.drawEllipse(QRectF(9.8, 9.8, 3.6, 3.6));
        p.drawLine(QPointF(8.2, 11.6), QPointF(9.8, 11.6));
    } else if (kind == "settings") {
        QLinearGradient gear(9, 3.5, 9, 14.5);
        gear.setColorAt(0.0, QColor("#8DA0B5"));
        gear.setColorAt(1.0, QColor("#4A5D73"));
        p.setBrush(gear);
        p.setPen(QPen(QColor("#1E293B"), 1.0));
        p.drawEllipse(QRectF(4.2, 4.2, 9.6, 9.6));
        p.setPen(QPen(QColor("#334155"), 2.0));
        p.drawLine(QPointF(9, 2.8), QPointF(9, 15.2));
        p.drawLine(QPointF(2.8, 9), QPointF(15.2, 9));
        p.setBrush(QColor("#E3EBF4"));
        p.setPen(QPen(QColor("#1E293B"), 1.0));
        p.drawEllipse(QRectF(6.9, 6.9, 4.2, 4.2));
    }
    return QIcon(px);
}