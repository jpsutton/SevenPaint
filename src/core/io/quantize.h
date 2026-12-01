// Median-cut colour quantiser shared by GIF and palette BMP output.
#pragma once

#include <QImage>

#include <cstdint>

namespace lp {

int quantizeImage(const QImage &image, int maxColors,
                  std::uint8_t palette[256][3], std::uint8_t *indices);

} // namespace lp
