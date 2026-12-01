#include "shapepath.h"

#include <QTransform>

namespace lp {

QPainterPath unitShapePath(int shapeIndex)
{
    QPainterPath p;
    p.addRect(QRectF(-50, -50, 100, 100));
    Q_UNUSED(shapeIndex);
    return p;
}

QPainterPath mappedPath(const QPainterPath &unit, QPointF start, QPointF end,
                        bool constrain, bool flipX, bool flipY, double rotationDeg)
{
    QPointF d = end - start;
    if (constrain) {
        const double m = qMax(qAbs(d.x()), qAbs(d.y()));
        d.setX(d.x() < 0 ? -m : m);
        d.setY(d.y() < 0 ? -m : m);
    }
    QTransform t;
    t.translate(start.x() + d.x() / 2, start.y() + d.y() / 2);
    t.scale(d.x() / 100.0, d.y() / 100.0);
    t.rotate(rotationDeg);
    if (flipX)
        t.scale(-1, 1);
    if (flipY)
        t.scale(1, -1);
    return t.map(unit);
}

} // namespace lp
