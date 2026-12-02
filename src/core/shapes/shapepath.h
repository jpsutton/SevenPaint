// Path helpers shared by shapes and tools.
#pragma once

#include "types.h"

#include <QPainterPath>
#include <QPointF>

namespace lp {

// Template shape in its native -50..50 box (empty for Line, Curve, Polygon).
QPainterPath unitShapePath(ShapeKind kind);
QPainterPath unitShapePath(int shapeIndex);

// Maps a unit-space path onto the dragged rectangle. The unit box is scaled to
// the rectangle, then rotated, flipped and translated to its centre, matching
// CDrawShapeOperation::CreateWorldTransformMatrix (scale -> rotate -> flip ->
// translate).
QPainterPath mappedPath(const QPainterPath &unit, QPointF start, QPointF end,
                        bool constrain = false, bool flipX = false, bool flipY = false,
                        double rotationDeg = 0.0);

// Full path for a template shape between two points (rounded rectangles are
// built in device space so their corner radius can be clamped to 16 px).
QPainterPath shapePath(ShapeKind kind, QPointF start, QPointF end);

} // namespace lp
