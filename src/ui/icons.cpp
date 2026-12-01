#include "icons.h"

#include <QHash>
#include <QPainterPath>

namespace lp {

void drawIcon(QPainter &painter, const QString &name, int size, bool dark)
{
    Q_UNUSED(dark);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal s = size;
    QPen pen(Qt::black, qMax(1.0, s / 12.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    if (name == "pencil") {
        painter.drawLine(QPointF(s * 0.2, s * 0.8), QPointF(s * 0.8, s * 0.2));
        painter.drawLine(QPointF(s * 0.1, s * 0.9), QPointF(s * 0.2, s * 0.8));
    } else if (name == "eraser") {
        painter.drawRoundedRect(QRectF(s * 0.2, s * 0.4, s * 0.6, s * 0.35), 2, 2);
    } else if (name == "fill") {
        QPainterPath p;
        p.moveTo(s * 0.2, s * 0.5);
        p.lineTo(s * 0.5, s * 0.2);
        p.lineTo(s * 0.8, s * 0.5);
        p.lineTo(s * 0.5, s * 0.8);
        p.closeSubpath();
        painter.drawPath(p);
    } else if (name == "picker") {
        painter.drawLine(QPointF(s * 0.2, s * 0.8), QPointF(s * 0.7, s * 0.3));
        painter.drawEllipse(QPointF(s * 0.75, s * 0.25), s * 0.08, s * 0.08);
    } else if (name == "text") {
        painter.drawLine(QPointF(s * 0.2, s * 0.2), QPointF(s * 0.8, s * 0.2));
        painter.drawLine(QPointF(s * 0.5, s * 0.2), QPointF(s * 0.5, s * 0.8));
    } else if (name == "zoom") {
        painter.drawEllipse(QPointF(s * 0.4, s * 0.4), s * 0.22, s * 0.22);
        painter.drawLine(QPointF(s * 0.58, s * 0.58), QPointF(s * 0.8, s * 0.8));
    } else if (name == "brush") {
        painter.drawLine(QPointF(s * 0.2, s * 0.8), QPointF(s * 0.7, s * 0.3));
        painter.drawLine(QPointF(s * 0.7, s * 0.3), QPointF(s * 0.8, s * 0.2));
    } else if (name == "shape") {
        painter.drawRect(QRectF(s * 0.2, s * 0.2, s * 0.6, s * 0.6));
    } else if (name == "select") {
        painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
        painter.drawRect(QRectF(s * 0.2, s * 0.2, s * 0.6, s * 0.6));
    } else if (name == "undo" || name == "redo") {
        const bool redo = name == "redo";
        QPainterPath p;
        p.moveTo(s * 0.2, s * 0.5);
        p.quadTo(s * 0.5, s * 0.1, s * 0.8, s * 0.5);
        painter.save();
        if (redo) {
            painter.translate(s, 0);
            painter.scale(-1, 1);
        }
        painter.drawPath(p);
        painter.restore();
    } else if (name == "save") {
        painter.drawRect(QRectF(s * 0.2, s * 0.2, s * 0.6, s * 0.6));
        painter.drawRect(QRectF(s * 0.35, s * 0.2, s * 0.3, s * 0.25));
    } else {
        painter.drawEllipse(QRectF(s * 0.25, s * 0.25, s * 0.5, s * 0.5));
    }
    painter.restore();
}

QPixmap iconPixmap(const QString &name, int size, bool dark, qreal dpr)
{
    QPixmap pixmap(QSize(size, size) * dpr);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    drawIcon(painter, name, size, dark);
    return pixmap;
}

QIcon icon(const QString &name, int size, bool dark)
{
    static QHash<QString, QIcon> cache;
    const QString key = QStringLiteral("%1/%2/%3").arg(name).arg(size).arg(dark);
    auto it = cache.find(key);
    if (it != cache.end())
        return it.value();
    QIcon result;
    for (qreal dpr : { 1.0, 1.25, 1.5, 2.0 })
        result.addPixmap(iconPixmap(name, size, dark, dpr));
    cache.insert(key, result);
    return result;
}

} // namespace lp
