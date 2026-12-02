// Airbrush scatter: 10 single pixels per tick, uniformly inside a circle of
// diameter (size + 1) & ~1 (minimum 4), matching CAirBrushTool::OnDrag.
#pragma once

#include "prng.h"
#include "types.h"

#include <QImage>
#include <QPointF>
#include <QRect>

#include <algorithm>

namespace lp {

struct AirbrushState {
    Pcg32 rng;
    QPointF center;
    int diameter = 4;
    int pixelsPerTick = 10;
};

inline int airbrushDiameter(int size)
{
    return std::max(4, (size + 1) & ~1);
}

// Scatters pixelsPerTick opaque pixels of `color` around state.center and
// returns the bounding rect of the pixels actually written (empty if none).
// The image must be Format_ARGB32_Premultiplied.
QRect airbrushTick(QImage &target, AirbrushState &state, Rgb color);

} // namespace lp
