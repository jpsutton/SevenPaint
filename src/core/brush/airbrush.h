// Airbrush scatter state: 10 pixels per tick in a circle.
#pragma once

#include "prng.h"

#include <QPointF>

namespace lp {

struct AirbrushState {
    Pcg32 rng;
    QPointF center;
    int diameter = 4;
    int pixelsPerTick = 10;
};

} // namespace lp
