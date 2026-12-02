#include "airbrush.h"

#include <cmath>

namespace lp {

QRect airbrushTick(QImage &target, AirbrushState &state, Rgb color)
{
    if (target.isNull() || target.format() != QImage::Format_ARGB32_Premultiplied)
        return {};

    const int d = std::max(4, state.diameter);
    const int r = d / 2;
    const int cx = int(std::floor(state.center.x()));
    const int cy = int(std::floor(state.center.y()));
    const QRgb pixel = color.toRgb();
    const int count = std::max(0, state.pixelsPerTick);

    QRect touched;
    for (int i = 0; i < count; ++i) {
        int dx;
        int dy;
        do {
            dx = state.rng.range(d + 1) - r;
            dy = state.rng.range(d + 1) - r;
        } while (dx * dx + dy * dy > r * r);
        const int x = cx + dx;
        const int y = cy + dy;
        if (x < 0 || y < 0 || x >= target.width() || y >= target.height())
            continue;
        reinterpret_cast<QRgb *>(target.scanLine(y))[x] = pixel;
        touched |= QRect(x, y, 1, 1);
    }
    return touched;
}

} // namespace lp
