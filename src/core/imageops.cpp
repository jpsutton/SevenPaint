#include "imageops.h"

#include <QPainter>
#include <QTransform>

#include <cmath>

namespace lp {

QRgb rgbToPx(Rgb c)
{
    const int r = int(std::lround(c.r * 255));
    const int g = int(std::lround(c.g * 255));
    const int b = int(std::lround(c.b * 255));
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
    QTransform t;
    t.rotate(90.0 * (quarterTurns % 4));
    return src.transformed(t, Qt::FastTransformation);
}

QImage flipImage(const QImage &src, bool horizontal)
{
    return src.mirrored(horizontal, !horizontal);
}

void invertImage(QImage &image)
{
    image.invertPixels(QImage::InvertRgb);
}

QImage stretchSkewImage(const QImage &src, int newW, int newH,
                        double skewXDeg, double skewYDeg,
                        Rgb background, bool transparentBackground)
{
    QImage out(qMax(1, newW), qMax(1, newH), QImage::Format_ARGB32_Premultiplied);
    out.fill(transparentBackground ? Qt::transparent : background.toQColor());
    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QTransform t;
    t.shear(std::tan(skewXDeg * M_PI / 180.0), std::tan(skewYDeg * M_PI / 180.0));
    p.setTransform(t);
    p.drawImage(QPointF(0, 0), src);
    return out;
}

} // namespace lp
