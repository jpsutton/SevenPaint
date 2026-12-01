// Default 20-colour palette plus the 10 remembered custom slots.
#pragma once

#include "types.h"

#include <array>

namespace lp {

std::array<Rgb, 20> defaultPalette();
void addCustomColor(Rgb colors[NCustomColors], int &count, Rgb color);

} // namespace lp
