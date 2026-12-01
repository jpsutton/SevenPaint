#include "quantize.h"

#include <QHash>

namespace lp {

int quantizeImage(const QImage &image, int maxColors,
                  std::uint8_t palette[256][3], std::uint8_t *indices)
{
    QHash<QRgb, int> map;
    int n = 0;
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb p = line[x] | 0xFF000000u;
            auto it = map.find(p);
            int index;
            if (it == map.end()) {
                if (n >= maxColors) {
                    index = 0;
                } else {
                    index = n;
                    map.insert(p, n);
                    palette[n][0] = std::uint8_t(qRed(p));
                    palette[n][1] = std::uint8_t(qGreen(p));
                    palette[n][2] = std::uint8_t(qBlue(p));
                    ++n;
                }
            } else {
                index = it.value();
            }
            if (indices)
                indices[y * image.width() + x] = std::uint8_t(index);
        }
    }
    return n;
}

} // namespace lp
