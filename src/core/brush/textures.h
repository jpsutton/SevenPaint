// Procedural value-noise textures, deterministic across platforms.
//
// Everything is integer maths (16.16 fixed point), so the output does not
// depend on the compiler's floating-point contraction or libm.
#pragma once

#include <QImage>

#include <cstdint>
#include <vector>

namespace lp {

// One periodic value-noise octave. Values are 0..65535, row-major,
// size * size entries. The lattice wraps, so the layer tiles seamlessly.
std::vector<std::uint16_t> valueNoiseLayer(int size, int cell, std::uint64_t seed);

// Sum of octaves of valueNoiseLayer, normalised to 0..255 and stored as
// QImage::Format_Alpha8.
QImage valueNoiseTexture(int size, std::uint64_t seed, int octaves = 4);

} // namespace lp
