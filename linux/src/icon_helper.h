#pragma once
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>

class IconHelper {
public:
    static QIcon createAppIcon(int size = 64) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);

        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        // Circular blue background matching Prosto
        QRectF bgRect(2, 2, size - 4, size - 4);
        p.setBrush(QColor(0, 120, 215));
        p.setPen(Qt::NoPen);
        p.drawEllipse(bgRect);

        // White scissors icon
        p.setPen(QPen(Qt::white, size * 0.07f, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        qreal s = size / 32.0;
        p.drawLine(QPointF(9 * s, 9 * s), QPointF(23 * s, 23 * s));
        p.drawLine(QPointF(23 * s, 9 * s), QPointF(9 * s, 23 * s));

        p.drawEllipse(QPointF(10 * s, 22 * s), 3 * s, 3 * s);
        p.drawEllipse(QPointF(22 * s, 22 * s), 3 * s, 3 * s);

        p.end();
        return QIcon(pixmap);
    }
};
