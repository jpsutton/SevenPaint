// Procedural value-noise textures, deterministic across platforms.
#pragma once

#include <QImage>

#include <cstdint>

namespace lp {

QImage valueNoiseTexture(int size, std::uint64_t seed, int octaves = 4);

} // namespace lp
