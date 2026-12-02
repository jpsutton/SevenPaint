#include "textures.h"

#include "prng.h"

#include <algorithm>
#include <cstdint>

namespace lp {

namespace {

constexpr std::uint32_t kScale = 1u << 16;  // 16.16 fixed point

std::uint32_t smoothstep(std::uint32_t t)
{
    // t in 0..65536; result = t^2 * (3 - 2t) in the same scale.
    const std::uint64_t tt = std::uint64_t(t) * t;
    const std::uint64_t factor = 3ull * kScale - 2ull * t;
    return static_cast<std::uint32_t>((tt * factor) / (std::uint64_t(kScale) * kScale));
}

std::uint32_t lerpFixed(std::uint32_t a, std::uint32_t b, std::uint32_t t)
{
    const std::int64_t delta = std::int64_t(b) - std::int64_t(a);
    return static_cast<std::uint32_t>(std::int64_t(a) + delta * std::int64_t(t) / kScale);
}

} // namespace

std::vector<std::uint16_t> valueNoiseLayer(int size, int cell, std::uint64_t seed)
{
    if (size <= 0)
        return {};
    cell = std::max(1, cell);

    // Lattice with one extra row/column so neighbouring cells can wrap.
    const int grid = size / cell + 1;
    const int period = std::max(1, grid - 1);
    Pcg32 rng(seed);
    std::vector<std::uint16_t> points(std::size_t(grid) * grid);
    for (auto &v : points)
        v = static_cast<std::uint16_t>(rng.next() >> 16);

    std::vector<std::uint16_t> out(std::size_t(size) * size);
    for (int y = 0; y < size; ++y) {
        const int gy = std::min(y / cell, period - 1);
        const int gy1 = (gy + 1) % period;
        const std::uint32_t ty =
            smoothstep(static_cast<std::uint32_t>((std::int64_t(y % cell) * kScale) / cell));
        for (int x = 0; x < size; ++x) {
            const int gx = std::min(x / cell, period - 1);
            const int gx1 = (gx + 1) % period;
            const std::uint32_t tx =
                smoothstep(static_cast<std::uint32_t>((std::int64_t(x % cell) * kScale) / cell));
            const std::uint32_t a = points[std::size_t(gy) * grid + gx];
            const std::uint32_t b = points[std::size_t(gy) * grid + gx1];
            const std::uint32_t c = points[std::size_t(gy1) * grid + gx];
            const std::uint32_t d = points[std::size_t(gy1) * grid + gx1];
            out[std::size_t(y) * size + x] = static_cast<std::uint16_t>(
                lerpFixed(lerpFixed(a, b, tx), lerpFixed(c, d, tx), ty));
        }
    }
    return out;
}

QImage valueNoiseTexture(int size, std::uint64_t seed, int octaves)
{
    if (size <= 0)
        return {};
    octaves = std::clamp(octaves, 1, 8);

    std::vector<std::uint64_t> sum(std::size_t(size) * size, 0);
    std::uint64_t totalAmplitude = 0;
    std::uint32_t amplitude = kScale;
    int cell = std::max(1, size / 16);
    while (cell > 1 && size % cell != 0)
        --cell;

    for (int o = 0; o < octaves; ++o) {
        const std::uint64_t octaveSeed = seed ^ (0x9E3779B97F4A7C15ull * std::uint64_t(o + 1));
        const std::vector<std::uint16_t> layer = valueNoiseLayer(size, cell, octaveSeed);
        for (std::size_t i = 0; i < sum.size(); ++i)
            sum[i] += std::uint64_t(layer[i]) * amplitude;
        totalAmplitude += amplitude;
        amplitude >>= 1;
        cell = std::max(1, cell >> 1);
        while (cell > 1 && size % cell != 0)
            --cell;
    }
    if (totalAmplitude == 0)
        totalAmplitude = 1;

    QImage image(size, size, QImage::Format_Alpha8);
    for (int y = 0; y < size; ++y) {
        auto *line = image.scanLine(y);
        for (int x = 0; x < size; ++x) {
            const std::uint64_t v = sum[std::size_t(y) * size + x] / totalAmplitude;
            line[x] = static_cast<std::uint8_t>((v * 255u + 32767u) / 65535u);
        }
    }
    return image;
}

} // namespace lp
