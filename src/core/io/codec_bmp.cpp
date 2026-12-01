#include "codec_bmp.h"

#include "imageops.h"
#include "quantize.h"

#include <QFile>

#include <cmath>
#include <cstdint>
#include <vector>

namespace lp {

bool saveBmp(const QImage &source, const QString &path, int bits,
             double dpiX, double dpiY, QString *error)
{
    const QImage image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int w = image.width();
    const int h = image.height();

    std::uint8_t palette[256][3] = {};
    std::vector<std::uint8_t> indices;
    int ncol = 0;

    if (bits == 1) {
        ncol = 2;
        palette[0][0] = palette[0][1] = palette[0][2] = 0;
        palette[1][0] = palette[1][1] = palette[1][2] = 255;
        indices.resize(size_t(w) * h);
        for (int y = 0; y < h; ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < w; ++x) {
                const Rgb c = pxToRgb(line[x]);
                indices[size_t(y) * w + x] =
                    (0.299 * c.r + 0.587 * c.g + 0.114 * c.b) >= 0.5;
            }
        }
    } else if (bits == 4 || bits == 8) {
        indices.resize(size_t(w) * h);
        quantizeImage(image, bits == 4 ? 16 : 256, palette, indices.data());
        ncol = 1 << bits;
    } else if (bits != 24) {
        if (error)
            *error = QStringLiteral("Unsupported BMP depth");
        return false;
    }

    const int rowBytes = ((w * bits + 31) / 32) * 4;
    const quint32 offset = 14 + 40 + quint32(ncol) * 4;
    const quint32 size = offset + quint32(rowBytes) * quint32(h);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    auto byte = [&file](std::uint8_t v) { file.putChar(char(v)); };
    auto put16 = [&](std::uint16_t v) {
        byte(std::uint8_t(v & 255));
        byte(std::uint8_t((v >> 8) & 255));
    };
    auto put32 = [&](std::uint32_t v) {
        put16(std::uint16_t(v & 0xFFFF));
        put16(std::uint16_t(v >> 16));
    };

    byte('B');
    byte('M');
    put32(size);
    put32(0);
    put32(offset);
    put32(40);
    put32(std::uint32_t(w));
    put32(std::uint32_t(h));
    put16(1);
    put16(std::uint16_t(bits));
    put32(0);
    put32(std::uint32_t(rowBytes) * std::uint32_t(h));
    put32(std::uint32_t(std::lround(dpiX / 0.0254)));
    put32(std::uint32_t(std::lround(dpiY / 0.0254)));
    put32(std::uint32_t(ncol));
    put32(0);
    for (int i = 0; i < ncol; ++i) {
        byte(palette[i][2]);
        byte(palette[i][1]);
        byte(palette[i][0]);
        byte(0);
    }

    std::vector<std::uint8_t> row;
    row.resize(size_t(rowBytes));
    for (int y = h - 1; y >= 0; --y) {
        std::fill(row.begin(), row.end(), 0);
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const size_t index = size_t(y) * w + x;
            if (bits == 24) {
                const Rgb c = pxToRgb(line[x]);
                row[size_t(x) * 3] = std::uint8_t(std::lround(c.b * 255));
                row[size_t(x) * 3 + 1] = std::uint8_t(std::lround(c.g * 255));
                row[size_t(x) * 3 + 2] = std::uint8_t(std::lround(c.r * 255));
            } else if (bits == 8) {
                row[size_t(x)] = indices[index];
            } else if (bits == 4) {
                row[size_t(x) / 2] |= indices[index] << ((x & 1) ? 0 : 4);
            } else if (indices[index]) {
                row[size_t(x) / 8] |= 0x80 >> (x & 7);
            }
        }
        if (file.write(reinterpret_cast<const char *>(row.data()), rowBytes) != rowBytes) {
            if (error)
                *error = file.errorString();
            return false;
        }
    }
    return true;
}

} // namespace lp
