#include "quantize.h"

#include "imageops.h"

#include <QHash>

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace lp {

namespace {

// Palette entries are opaque RGB. Un-premultiply first, matching the legacy
// px_to_rgb() used by the 24-bit BMP path (alpha 0 becomes white).
QRgb opaqueRgb(QRgb pixel)
{
    return rgbToPx(pxToRgb(pixel));
}

} // namespace

namespace {

struct Box {
    int lo[3];
    int hi[3];
    int count;
};

struct Quantizer {
    std::uint32_t hist[32768] = {};

    void shrink(Box *b)
    {
        int lo[3] = { 31, 31, 31 };
        int hi[3] = { 0, 0, 0 };
        b->count = 0;
        for (int r = b->lo[0]; r <= b->hi[0]; ++r)
            for (int g = b->lo[1]; g <= b->hi[1]; ++g)
                for (int bl = b->lo[2]; bl <= b->hi[2]; ++bl) {
                    const std::uint32_t n = hist[(r << 10) | (g << 5) | bl];
                    if (!n)
                        continue;
                    b->count += int(n);
                    lo[0] = std::min(lo[0], r);
                    hi[0] = std::max(hi[0], r);
                    lo[1] = std::min(lo[1], g);
                    hi[1] = std::max(hi[1], g);
                    lo[2] = std::min(lo[2], bl);
                    hi[2] = std::max(hi[2], bl);
                }
        if (b->count) {
            std::memcpy(b->lo, lo, sizeof lo);
            std::memcpy(b->hi, hi, sizeof hi);
        }
    }
};

} // namespace

int quantizeImage(const QImage &image, int maxColors,
                  std::uint8_t palette[256][3], std::uint8_t *indices)
{
    const int w = image.width();
    const int h = image.height();
    const QImage src = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);

    std::memset(palette, 0, 256 * 3);

    // Exact palette when the image has few enough colours.
    QHash<QRgb, int> exact;
    int n = 0;
    bool fits = true;
    for (int y = 0; y < h && fits; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb v = opaqueRgb(line[x]);
            if (!exact.contains(v)) {
                if (n == maxColors) {
                    fits = false;
                    break;
                }
                palette[n][0] = std::uint8_t(qRed(v));
                palette[n][1] = std::uint8_t(qGreen(v));
                palette[n][2] = std::uint8_t(qBlue(v));
                exact.insert(v, n);
                ++n;
            }
        }
    }
    if (fits) {
        for (int y = 0; y < h; ++y) {
            const auto *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            for (int x = 0; x < w; ++x)
                indices[y * w + x] = std::uint8_t(exact.value(opaqueRgb(line[x])));
        }
        return std::max(n, 2);
    }

    Quantizer q;
    for (int y = 0; y < h; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb v = opaqueRgb(line[x]);
            q.hist[(((v >> 19) & 31) << 10) | (((v >> 11) & 31) << 5) | ((v >> 3) & 31)]++;
        }
    }

    Box boxes[256];
    int nb = 1;
    boxes[0] = Box { { 0, 0, 0 }, { 31, 31, 31 }, 0 };
    q.shrink(&boxes[0]);
    while (nb < maxColors) {
        int best = -1, bestv = 0, axis = 0;
        for (int i = 0; i < nb; ++i)
            for (int a = 0; a < 3; ++a) {
                const int v = (boxes[i].hi[a] - boxes[i].lo[a]) * (boxes[i].count > 1 ? 1 : 0);
                if (v > bestv) {
                    bestv = v;
                    best = i;
                    axis = a;
                }
            }
        if (best < 0)
            break;
        Box *b = &boxes[best];
        const std::uint64_t half = std::uint64_t(b->count) / 2;
        std::uint64_t acc = 0;
        std::uint64_t proj[32] = {};
        for (int r = b->lo[0]; r <= b->hi[0]; ++r)
            for (int g = b->lo[1]; g <= b->hi[1]; ++g)
                for (int bl = b->lo[2]; bl <= b->hi[2]; ++bl) {
                    int cc[3] = { r, g, bl };
                    proj[cc[axis]] += q.hist[(r << 10) | (g << 5) | bl];
                }
        int cut = b->lo[axis];
        for (int c = b->lo[axis]; c < b->hi[axis]; ++c) {
            acc += proj[c];
            cut = c;
            if (acc >= half)
                break;
        }
        Box nbx = *b;
        b->hi[axis] = cut;
        nbx.lo[axis] = cut + 1;
        q.shrink(b);
        q.shrink(&nbx);
        boxes[nb++] = nbx;
    }

    for (int i = 0; i < nb; ++i) {
        double sr = 0, sg = 0, sb = 0, cnt = 0;
        Box *b = &boxes[i];
        for (int r = b->lo[0]; r <= b->hi[0]; ++r)
            for (int g = b->lo[1]; g <= b->hi[1]; ++g)
                for (int bl = b->lo[2]; bl <= b->hi[2]; ++bl) {
                    const std::uint32_t c = q.hist[(r << 10) | (g << 5) | bl];
                    sr += c * (r * 8 + 4);
                    sg += c * (g * 8 + 4);
                    sb += c * (bl * 8 + 4);
                    cnt += c;
                }
        if (cnt == 0)
            cnt = 1;
        palette[i][0] = std::uint8_t(sr / cnt);
        palette[i][1] = std::uint8_t(sg / cnt);
        palette[i][2] = std::uint8_t(sb / cnt);
    }

    std::int16_t lut[32768];
    for (auto &v : lut)
        v = -1;
    for (int y = 0; y < h; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb v = opaqueRgb(line[x]);
            const int key = (((v >> 19) & 31) << 10) | (((v >> 11) & 31) << 5) | ((v >> 3) & 31);
            if (lut[key] < 0) {
                const int r = qRed(v), g = qGreen(v), b = qBlue(v);
                int bi = 0, bd = 1 << 30;
                for (int i = 0; i < nb; ++i) {
                    const int d = (r - palette[i][0]) * (r - palette[i][0])
                        + (g - palette[i][1]) * (g - palette[i][1])
                        + (b - palette[i][2]) * (b - palette[i][2]);
                    if (d < bd) {
                        bd = d;
                        bi = i;
                    }
                }
                lut[key] = std::int16_t(bi);
            }
            indices[y * w + x] = std::uint8_t(lut[key]);
        }
    }
    return nb;
}

} // namespace lp
