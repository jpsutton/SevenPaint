#include "shapepath.h"

#include "shapetable.h"

#include <QLineF>
#include <QTransform>

#include <algorithm>
#include <cmath>

namespace lp {
namespace {

// The captured primitive tables have 1-2 unit gaps between consecutive
// primitives. cairo's stroker absorbs them, Qt's miter stroker turns them into
// spikes, so join nearly-coincident endpoints exactly.
constexpr double MergeDistance = 2.0;

// cairo's "has current point" state, which QPainterPath does not expose.
void segStart(QPainterPath &path, bool &hasCurrent, QPointF p)
{
    if (!hasCurrent) {
        path.moveTo(p);
        hasCurrent = true;
        return;
    }
    if (QLineF(path.currentPosition(), p).length() < MergeDistance)
        return;
    path.lineTo(p);
}

constexpr double Pi = 3.14159265358979323846;

QPointF arcStart(const QRectF &rect, double startDeg)
{
    const double a = startDeg * Pi / 180.0;
    const QPointF centre = rect.center();
    // Qt parameterises arcs as (cx + rx cos, cy - ry sin): positive angles go
    // counter-clockwise on screen.
    return QPointF(centre.x() + rect.width() / 2 * std::cos(a),
                   centre.y() - rect.height() / 2 * std::sin(a));
}

// Appends a Qt arc, stitching its start to the current point instead of
// letting Qt insert a jog line (cairo's cairo_arc() connects the same way but
// its stroker handles the resulting cusp without artifacts).
void appendArc(QPainterPath &path, bool &hasCurrent, QRectF rect,
               double startDeg, double sweepDeg)
{
    QPointF start = arcStart(rect, startDeg);
    if (hasCurrent) {
        const QPointF cur = path.currentPosition();
        if (QLineF(cur, start).length() < MergeDistance) {
            rect.translate(cur - start);
            start = cur;
        }
        if (QLineF(path.currentPosition(), start).length() > 1e-9)
            path.lineTo(start);
    } else {
        path.moveTo(start);
    }
    hasCurrent = true;

    QPainterPath tmp;
    tmp.moveTo(start);
    tmp.arcTo(rect, startDeg, sweepDeg);
    // tmp begins with moveTo(start) and a lineTo(start); copy only the curves.
    int i = 1;
    if (i < tmp.elementCount() && tmp.elementAt(i).type == QPainterPath::LineToElement)
        ++i;
    for (; i < tmp.elementCount();) {
        const QPainterPath::Element e = tmp.elementAt(i);
        switch (e.type) {
        case QPainterPath::MoveToElement:
            path.moveTo(e.x, e.y);
            ++i;
            break;
        case QPainterPath::LineToElement:
            path.lineTo(e.x, e.y);
            ++i;
            break;
        case QPainterPath::CurveToElement: {
            const QPainterPath::Element c1 = tmp.elementAt(i + 1);
            const QPainterPath::Element c2 = tmp.elementAt(i + 2);
            path.cubicTo(e.x, e.y, c1.x, c1.y, c2.x, c2.y);
            i += 3;
            break;
        }
        default:
            ++i;
            break;
        }
    }
}

} // namespace

QPainterPath unitShapePath(ShapeKind kind)
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const ShapeTemplate &t = shapeTemplate(kind);
    bool hasCurrent = false;
    for (int i = 0; i < t.count; ++i) {
        const Prim &prim = t.prims[i];
        const double *v = prim.v;
        switch (prim.type) {
        case PrimType::Line:
            segStart(path, hasCurrent, QPointF(v[0], v[1]));
            path.lineTo(v[2], v[3]);
            break;
        case PrimType::Bezier:
            segStart(path, hasCurrent, QPointF(v[0], v[1]));
            path.cubicTo(v[2], v[3], v[4], v[5], v[6], v[7]);
            break;
        case PrimType::Arc:
            // cairo angles are radians, clockwise on screen; Qt arcTo takes
            // degrees, counter-clockwise positive: negate both.
            appendArc(path, hasCurrent, QRectF(v[0], v[1], v[2] - v[0], v[3] - v[1]),
                      -v[4], -v[5]);
            break;
        case PrimType::Ellipse:
            path.addEllipse(QRectF(v[0], v[1], v[2] - v[0], v[3] - v[1]));
            hasCurrent = true;
            break;
        case PrimType::RoundRect:
            break;
        }
    }
    if (!path.isEmpty())
        path.closeSubpath();
    return path;
}

QPainterPath unitShapePath(int shapeIndex)
{
    if (shapeIndex < 0 || shapeIndex >= shapeCount)
        return QPainterPath();
    return unitShapePath(ShapeKind(shapeIndex));
}

QPainterPath mappedPath(const QPainterPath &unit, QPointF start, QPointF end,
                        bool constrain, bool flipX, bool flipY, double rotationDeg)
{
    QPointF d = end - start;
    if (constrain) {
        const double m = std::max(std::abs(d.x()), std::abs(d.y()));
        d.setX(d.x() < 0 ? -m : m);
        d.setY(d.y() < 0 ? -m : m);
    }
    double sx = d.x() / 100.0;
    double sy = d.y() / 100.0;
    if (std::abs(sx) < 1e-6)
        sx = sx < 0 ? -1e-6 : 1e-6;
    if (std::abs(sy) < 1e-6)
        sy = sy < 0 ? -1e-6 : 1e-6;

    // QTransform composes calls in reverse: the last call is applied first to
    // the point. Written in reverse so the point sees scale, rotate, flip,
    // translate, as in the legacy world transform.
    QTransform t;
    t.translate(start.x() + d.x() / 2.0, start.y() + d.y() / 2.0);
    if (flipY)
        t.scale(1, -1);
    if (flipX)
        t.scale(-1, 1);
    if (rotationDeg != 0.0)
        t.rotate(rotationDeg);
    t.scale(sx, sy);
    return t.map(unit);
}

QPainterPath shapePath(ShapeKind kind, QPointF start, QPointF end)
{
    if (kind == ShapeKind::RoundRect) {
        // CPrimitiveRoundedRect: radius min(16 px, w/2, h/2) in device units.
        const QRectF r = QRectF(start, end).normalized();
        const double radius = std::min({ 16.0, r.width() / 2.0, r.height() / 2.0 });
        QPainterPath path;
        path.setFillRule(Qt::WindingFill);
        path.addRoundedRect(r, radius, radius);
        return path;
    }
    return mappedPath(unitShapePath(kind), start, end);
}

} // namespace lp
