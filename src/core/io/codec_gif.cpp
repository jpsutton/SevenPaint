#include "codec_gif.h"

#include "quantize.h"

#include <QFile>
#include <QHash>

#include <cstdint>
#include <memory>
#include <vector>

namespace lp {

namespace {

struct BitOut {
    QFile *file = nullptr;
    std::uint8_t buffer[256] = {};
    int count = 0;
    std::uint32_t accumulator = 0;
    int bits = 0;
};

void flushBlock(BitOut &b)
{
    if (!b.count)
        return;
    b.file->putChar(char(b.count));
    b.file->write(reinterpret_cast<const char *>(b.buffer), b.count);
    b.count = 0;
}

void putCode(BitOut &b, int code, int size)
{
    b.accumulator |= std::uint32_t(code) << b.bits;
    b.bits += size;
    while (b.bits >= 8) {
        b.buffer[b.count++] = std::uint8_t(b.accumulator & 255);
        if (b.count == 255)
            flushBlock(b);
        b.accumulator >>= 8;
        b.bits -= 8;
    }
}

void put16(QFile &file, unsigned v)
{
    file.putChar(char(v & 255));
    file.putChar(char((v >> 8) & 255));
}

} // namespace

bool saveGif(const QImage &source, const QString &path, QString *error)
{
    const QImage image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int w = image.width();
    const int h = image.height();

    std::uint8_t palette[256][3] = {};
    std::vector<std::uint8_t> indices(size_t(w) * h);
    const int n = quantizeImage(image, 256, palette, indices.data());

    int depth = 1;
    while ((1 << depth) < n)
        ++depth;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    file.write("GIF89a", 6);
    put16(file, unsigned(w));
    put16(file, unsigned(h));
    file.putChar(char(0x80 | ((depth - 1) << 4) | (depth - 1)));
    file.putChar(char(0));
    file.putChar(char(0));
    for (int i = 0; i < (1 << depth); ++i) {
        file.putChar(char(i < n ? palette[i][0] : 0));
        file.putChar(char(i < n ? palette[i][1] : 0));
        file.putChar(char(i < n ? palette[i][2] : 0));
    }
    file.putChar(char(0x2C));
    put16(file, 0);
    put16(file, 0);
    put16(file, unsigned(w));
    put16(file, unsigned(h));
    file.putChar(char(0));

    const int minCodeSize = depth < 2 ? 2 : depth;
    file.putChar(char(minCodeSize));

    BitOut b;
    b.file = &file;
    int clear = 1 << minCodeSize;
    int eoi = clear + 1;
    int next = eoi + 1;
    int size = minCodeSize + 1;

    QHash<std::uint32_t, int> dict;
    putCode(b, clear, size);
    int prefix = indices[0];
    for (size_t i = 1; i < size_t(w) * h; ++i) {
        const int c = indices[i];
        const std::uint32_t key = (std::uint32_t(prefix + 1) << 8) | std::uint32_t(c);
        auto it = dict.constFind(key);
        if (it != dict.constEnd()) {
            prefix = it.value();
            continue;
        }
        putCode(b, prefix, size);
        if (next < 4096) {
            dict.insert(key, next);
            if (next == (1 << size) && size < 12)
                ++size;
            ++next;
        } else {
            putCode(b, clear, size);
            dict.clear();
            next = eoi + 1;
            size = minCodeSize + 1;
        }
        prefix = c;
    }
    putCode(b, prefix, size);
    putCode(b, eoi, size);
    if (b.bits)
        b.buffer[b.count++] = std::uint8_t(b.accumulator & 255);
    flushBlock(b);
    file.putChar(char(0));
    file.putChar(char(0x3B));
    return true;
}

} // namespace lp
