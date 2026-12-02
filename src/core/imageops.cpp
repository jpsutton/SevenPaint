#include "imageops.h"

#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cmath>

namespace lp {

QRgb rgbToPx(Rgb c)
{
    const int r = int(std::lround(std::clamp(c.r, 0.0, 1.0) * 255));
    const int g = int(std::lround(std::clamp(c.g, 0.0, 1.0) * 255));
    const int b = int(std::lround(std::clamp(c.b, 0.0, 1.0) * 255));
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

Rgb pxToRgb(QRgb p)
{
    const unsigned a = p >> 24;
    if (a == 0)
        return { 1, 1, 1 };
    Rgb c { ((p >> 16) & 255) / 255.0, ((p >> 8) & 255) / 255.0, (p & 255) / 255.0 };
    if (a != 255) {
        c.r = c.r * 255 / a;
        c.g = c.g * 255 / a;
        c.b = c.b * 255 / a;
    }
    return c;
}

QImage newImage(int w, int h, Rgb fill)
{
    QImage image(qMax(1, w), qMax(1, h), QImage::Format_ARGB32_Premultiplied);
    image.fill(fill.toQColor());
    return image;
}

QImage copyImage(const QImage &src)
{
    return src.copy();
}

QImage rotateImage(const QImage &src, int quarterTurns)
{
    const int q = ((quarterTurns % 4) + 4) % 4;
    if (q == 0 || src.isNull())
        return src.copy();
    const int w = src.width();
    const int h = src.height();
    const int nw = (q % 2) ? h : w;
    const int nh = (q % 2) ? w : h;
    QImage out(nw, nh, QImage::Format_ARGB32_Premultiplied);
    for (int dy = 0; dy < nh; ++dy) {
        QRgb *row = reinterpret_cast<QRgb *>(out.scanLine(dy));
        for (int dx = 0; dx < nw; ++dx) {
            int sx = 0, sy = 0;
            switch (q) {
            case 1: sx = dy; sy = h - 1 - dx; break;          // 90 right
            case 2: sx = w - 1 - dx; sy = h - 1 - dy; break;  // 180
            case 3: sx = w - 1 - dy; sy = dx; break;           // 90 left
            }
            row[dx] = reinterpret_cast<const QRgb *>(src.constScanLine(sy))[sx];
        }
    }
    return out;
}

QImage flipImage(const QImage &src, bool horizontal)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    return src.flipped(horizontal ? Qt::Horizontal : Qt::Vertical);
#else
    return src.mirrored(horizontal, !horizontal);
#endif
}

void invertImage(QImage &image)
{
    // Premultiplied: the inverted channel is alpha - channel, not 255 - channel.
    const int w = image.width();
    const int h = image.height();
    for (int y = 0; y < h; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb v = row[x];
            const unsigned a = v >> 24;
            const unsigned r = a - ((v >> 16) & 255);
            const unsigned g = a - ((v >> 8) & 255);
            const unsigned b = a - (v & 255);
            row[x] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }
}

QImage stretchSkewImage(const QImage &src, int newW, int newH,
                        double skewXDeg, double skewYDeg,
                        Rgb background, bool transparentBackground)
{
    const int w = src.width();
    const int h = src.height();
    constexpr double pi = 3.14159265358979323846;
    const double th = std::tan(skewXDeg * pi / 180.0);
    const double tv = std::tan(skewYDeg * pi / 180.0);
    int ow = newW + int(std::ceil(std::fabs(th) * newH));
    int oh = newH + int(std::ceil(std::fabs(tv) * newW));
    if (ow < 1)
        ow = 1;
    if (oh < 1)
        oh = 1;

    QImage out(ow, oh, QImage::Format_ARGB32_Premultiplied);
    out.fill(transparentBackground ? QColor(Qt::transparent) : background.toQColor());

    QPainter p(&out);
    const double ox = th < 0 ? -th * newH : 0;
    const double oy = tv < 0 ? -tv * newW : 0;
    const bool nearest = newW >= w && newH >= h && skewXDeg == 0 && skewYDeg == 0;
    p.setRenderHint(QPainter::SmoothPixmapTransform, !nearest);
    // Same matrix as the legacy code: x' = x + th*y + ox, y' = tv*x + y + oy.
    const QTransform m(1, tv, th, 1, ox, oy);
    p.setTransform(m);
    p.scale(double(newW) / w, double(newH) / h);
    p.drawImage(QPointF(0, 0), src);
    return out;
}

QImage cropImage(const QImage &src, const QRect &rect, Rgb fill)
{
    const QRect r = rect.normalized();
    QImage out(qMax(1, r.width()), qMax(1, r.height()),
               QImage::Format_ARGB32_Premultiplied);
    out.fill(fill.toQColor());
    QPainter p(&out);
    p.drawImage(QPoint(0, 0), src, r);
    return out;
}

QImage resizeCanvasImage(const QImage &src, int w, int h, Rgb fill)
{
    QImage out(qMax(1, w), qMax(1, h), QImage::Format_ARGB32_Premultiplied);
    out.fill(fill.toQColor());
    QPainter p(&out);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawImage(0, 0, src);
    return out;
}

void monochromeImage(QImage &image)
{
    // 50% luminance threshold; the result is opaque black or white.
    const int w = image.width();
    const int h = image.height();
    for (int y = 0; y < h; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const Rgb c = pxToRgb(row[x]);
            const double l = 0.299 * c.r + 0.587 * c.g + 0.114 * c.b;
            row[x] = l >= 0.5 ? 0xFFFFFFFFu : 0xFF000000u;
        }
    }
}

} // namespace lp
