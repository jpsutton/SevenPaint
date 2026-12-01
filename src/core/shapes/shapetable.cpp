#include "shapetable.h"

#include <QStringList>

namespace lp {

const char *shapeName(ShapeKind kind)
{
    static const char *names[] = {
        "Line", "Curve", "Oval", "Rectangle", "Rounded rectangle",
        "Polygon", "Triangle", "Right triangle", "Diamond", "Pentagon",
        "Hexagon", "Right arrow", "Left arrow", "Up arrow", "Down arrow",
        "4-point star", "5-point star", "6-point star", "Rounded callout",
        "Oval callout", "Cloud callout", "Heart", "Lightning"
    };
    const int i = int(kind);
    return (i >= 0 && i < shapeCount) ? names[i] : "";
}

const char *brushName(BrushKind kind)
{
    static const char *names[] = {
        "Brush", "Calligraphy 1", "Calligraphy 2", "Airbrush", "Oil",
        "Crayon", "Marker", "Natural pencil", "Watercolor"
    };
    const int i = int(kind);
    return (i >= 0 && i < brushCount) ? names[i] : "";
}

const char *mediaName(MediaKind kind)
{
    static const char *names[] = {
        "None", "Solid", "Crayon", "Marker", "Oil", "Natural pencil", "Watercolor"
    };
    const int i = int(kind);
    return (i >= 0 && i < mediaCount) ? names[i] : "";
}

void shapeBuildPath(QPainterPath &out, ShapeKind kind, QPointF start, QPointF end)
{
    out = QPainterPath();
    const QRectF r = QRectF(start, end).normalized();
    switch (kind) {
    case ShapeKind::Line:
        out.moveTo(start);
        out.lineTo(end);
        break;
    case ShapeKind::Oval:
        out.addEllipse(r);
        break;
    case ShapeKind::Rect:
    case ShapeKind::Polygon:
    case ShapeKind::Triangle:
    case ShapeKind::RightTriangle:
    case ShapeKind::Diamond:
    case ShapeKind::Pentagon:
    case ShapeKind::Hexagon:
    case ShapeKind::RightArrow:
    case ShapeKind::LeftArrow:
    case ShapeKind::UpArrow:
    case ShapeKind::DownArrow:
    case ShapeKind::Star4:
    case ShapeKind::Star5:
    case ShapeKind::Star6:
    case ShapeKind::RoundRectCallout:
    case ShapeKind::OvalCallout:
    case ShapeKind::CloudCallout:
    case ShapeKind::Heart:
    case ShapeKind::Lightning:
    case ShapeKind::RoundRect:
        out.addRect(r);
        break;
    case ShapeKind::Curve:
        out.moveTo(start);
        out.quadTo(QPointF((start.x() + end.x()) / 2, start.y()), end);
        break;
    default:
        break;
    }
}

} // namespace lp
