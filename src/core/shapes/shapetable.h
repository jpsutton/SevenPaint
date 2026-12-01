// Shape names and the ordered primitive table that replaces the C99
// designated initialisers in the legacy shapes.c.
#pragma once

#include "types.h"

#include <QPainterPath>

namespace lp {

// One drawing primitive of a template shape, in the -50..-50..50..50 unit box.
// The double fields have the same meaning as the legacy `Prim.v` array:
//   Line:    x0 y0 x1 y1
//   Bezier:  x0 y0 c1x c1y c2x c2y x1 y1
//   Arc:     left top right bottom startDeg sweepDeg
//   Ellipse: left top right bottom
//   RoundRect: left top right bottom
enum class PrimType { Line, Bezier, Arc, Ellipse, RoundRect };

struct Prim {
    PrimType type = PrimType::Line;
    double v[8] = {};
};

struct ShapeTemplate {
    const Prim *prims = nullptr;
    int count = 0;
};

// Table entry for a shape. Shapes drawn as free points (Line, Curve, Polygon)
// have an empty template.
const ShapeTemplate &shapeTemplate(ShapeKind kind);

const char *shapeName(ShapeKind kind);
const char *brushName(BrushKind kind);
const char *mediaName(MediaKind kind);

// Convenience wrapper: build the mapped path for a template shape.
void shapeBuildPath(QPainterPath &out, ShapeKind kind,
                    QPointF start, QPointF end);

} // namespace lp
