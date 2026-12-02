#include "palette.h"

#include <cmath>

namespace lp {

std::array<Rgb, 20> defaultPalette()
{
    static const QRgb colors[20] = {
        0x000000, 0x7F7F7F, 0x880015, 0xED1C24, 0xFF7F27,
        0xFFF200, 0x22B14C, 0x00A2E8, 0x3F48CC, 0xA349A4,
        0xFFFFFF, 0xC3C3C3, 0xB97A57, 0xFFAEC9, 0xFFC90E,
        0xEFE4B0, 0xB5E61D, 0x99D9EA, 0x7092BE, 0xC8BFE7,
    };
    std::array<Rgb, 20> out;
    for (int i = 0; i < 20; ++i)
        out[i] = Rgb::fromRgb(colors[i]);
    return out;
}

void addCustomColor(Rgb colors[NCustomColors], int &count, Rgb color)
{
    // CColors::AddNewColor: an existing (within 1e-3) colour is left where it
    // is; otherwise the oldest slot is replaced.
    for (int i = 0; i < count; ++i) {
        if (std::fabs(colors[i].r - color.r) < 1e-3
            && std::fabs(colors[i].g - color.g) < 1e-3
            && std::fabs(colors[i].b - color.b) < 1e-3)
            return;
    }
    if (count < NCustomColors) {
        colors[count++] = color;
        return;
    }
    for (int i = 0; i + 1 < NCustomColors; ++i)
        colors[i] = colors[i + 1];
    colors[NCustomColors - 1] = color;
}

} // namespace lp
