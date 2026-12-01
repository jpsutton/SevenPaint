// Path helpers shared by shapes and tools.
#pragma once

#include <QPainterPath>
#include <QPointF>

namespace lp {

QPainterPath unitShapePath(int shapeIndex);   // shape in a -50..50 box
QPainterPath mappedPath(const QPainterPath &unit, QPointF start, QPointF end,
                        bool constrain = false, bool flipX = false, bool flipY = false,
                        double rotationDeg = 0.0);

} // namespace lp
