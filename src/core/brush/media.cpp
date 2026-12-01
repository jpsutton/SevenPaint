#include "media.h"

#include "textures.h"

#include <QPainter>
#include <QPen>

namespace lp {

void brushStrokeBegin(BrushKind, Rgb, int, QPointF) {}
void brushStrokeTo(QPointF, double) {}
void brushStrokeEnd() {}
void brushAirbrushTick() {}

void mediaStrokePath(QPainter &painter, MediaKind media, Rgb color, int size,
                     const QPainterPath &path, bool closed)
{
    Q_UNUSED(media);
    QPen pen(color.toQColor(), size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(closed ? path : path);
}

void mediaFillPath(QPainter &painter, MediaKind media, Rgb color, int,
                   const QPainterPath &path)
{
    Q_UNUSED(media);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color.toQColor());
    painter.drawPath(path);
}

QImage mediaTexture(MediaKind media)
{
    if (media == MediaKind::None)
        return {};
    return valueNoiseTexture(256, std::uint64_t(int(media)) + 1);
}

QImage brushPreview(BrushKind kind, int width, int height)
{
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Qt::black, 1 + int(kind) % 4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(4, height / 2.0), QPointF(width - 4, height / 2.0));
    return image;
}

} // namespace lp
