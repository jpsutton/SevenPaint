// Shape names and the ordered table that replaces the C99 designated
// initialisers in the legacy shapes.c.
#pragma once

#include "types.h"

#include <QPainterPath>

namespace lp {

const char *shapeName(ShapeKind kind);
const char *brushName(BrushKind kind);
const char *mediaName(MediaKind kind);

void shapeBuildPath(QPainterPath &out, ShapeKind kind,
                    QPointF start, QPointF end);

} // namespace lp
