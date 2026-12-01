#include "textures.h"

#include "prng.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lp {

static double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }

static double lerp(double a, double b, double t) { return a + (b - a) * t; }

QImage valueNoiseTexture(int size, std::uint64_t seed, int octaves)
{
    Pcg32 rng(seed);
    const int grids = 8;
    std::vector<double> lattice(size_t(grids * grids));
    for (auto &v : lattice) {
        v = rng.uniform();
    }

    QImage image(size, size, QImage::Format_Alpha8);
    double amplitude = 1.0;
    double total = 0.0;
    for (int o = 0; o < octaves; ++o) {
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                const double fx = x * (grids - 1.0) / size;
                const double fy = y * (grids - 1.0) / size;
                const int x0 = std::clamp(int(fx), 0, grids - 2);
                const int y0 = std::clamp(int(fy), 0, grids - 2);
                const double tx = fade(fx - x0);
                const double ty = fade(fy - y0);
                const double a = lattice[size_t(y0 * grids + x0)];
                const double b = lattice[size_t(y0 * grids + x0 + 1)];
                const double c = lattice[size_t((y0 + 1) * grids + x0)];
                const double d = lattice[size_t((y0 + 1) * grids + x0 + 1)];
                const double v = lerp(lerp(a, b, tx), lerp(c, d, tx), ty);
                const int px = std::clamp(int(image.constScanLine(y)[x] + v * amplitude * 255.0), 0, 255);
                image.scanLine(y)[x] = std::uint8_t(px);
            }
        }
        total += amplitude;
        amplitude *= 0.5;
    }
    if (total > 0) {
        for (int y = 0; y < size; ++y) {
            auto *line = image.scanLine(y);
            for (int x = 0; x < size; ++x)
                line[x] = std::uint8_t(std::min(255.0, line[x] / total));
        }
    }
    return image;
}

} // namespace lp
