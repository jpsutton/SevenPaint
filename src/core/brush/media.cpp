#include "media.h"

#include "prng.h"
#include "textures.h"

#include <QBrush>
#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QRadialGradient>
#include <QTransform>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lp {

namespace {

constexpr int kTexSize = 256;
constexpr double kPi = 3.14159265358979323846;
constexpr double kSqrtHalf = 0.70710678118654752440;

// ---- deterministic media textures ----------------------------------------
// Integer blend of three noise octaves, mirroring the legacy generator but
// with a platform-independent PRNG and fixed-point maths.

constexpr std::uint32_t kFull = 65535;

std::uint64_t layerSeed(MediaKind media, int layer)
{
    return 0x4C50425445ull + std::uint64_t(media) * 0x9E3779B1ull
        + std::uint64_t(layer) * 0x85EBCA77ull;
}

std::uint32_t clampFull(std::uint64_t v)
{
    return static_cast<std::uint32_t>(std::min<std::uint64_t>(v, kFull));
}

QImage makeMediaTexture(MediaKind media)
{
    const std::vector<std::uint16_t> n1 = valueNoiseLayer(kTexSize, 4, layerSeed(media, 0));
    const std::vector<std::uint16_t> n2 = valueNoiseLayer(kTexSize, 16, layerSeed(media, 1));
    const std::vector<std::uint16_t> n3 = valueNoiseLayer(kTexSize, 2, layerSeed(media, 2));

    QImage image(kTexSize, kTexSize, QImage::Format_Alpha8);
    for (int y = 0; y < kTexSize; ++y) {
        auto *line = image.scanLine(y);
        for (int x = 0; x < kTexSize; ++x) {
            const std::size_t i = std::size_t(y) * kTexSize + x;
            std::uint32_t v = kFull;
            switch (media) {
            case MediaKind::Crayon: {  // paper grain: coarse speckles
                const std::uint32_t g = (n3[i] * 3u + n1[i] * 2u) / 5u;
                v = g > 27525u ? kFull : (g * 5u) / 6u;
                break;
            }
            case MediaKind::NaturalPencil: {  // fine graphite grain, lighter
                const std::uint32_t g = (n3[i] * 7u + n1[i] * 3u) / 10u;
                const std::uint32_t core = g > 32768u ? kFull : clampFull(std::uint64_t(g) * 6u / 5u);
                v = std::min<std::uint32_t>(55705u, 16384u + std::uint32_t(std::uint64_t(core) * 39321u / kFull));
                break;
            }
            case MediaKind::Oil: {  // horizontal bristle streaks
                const std::uint32_t streak = n1[std::size_t(y) * kTexSize + (x / 8) % kTexSize];
                const std::uint32_t row = n3[std::size_t(y) * kTexSize + (x / 32) % kTexSize];
                const std::uint32_t inner = (streak * 3u + row * 2u) / 5u;
                v = 49151u + inner / 4u;
                break;
            }
            case MediaKind::Watercolor:  // soft blotches, transparent
                v = 19661u + n2[i] / 4u + n1[i] / 10u;
                break;
            case MediaKind::Marker:
                v = 36045u;
                break;
            default:
                v = kFull;
                break;
            }
            line[x] = static_cast<std::uint8_t>((std::uint32_t(v) * 255u + 32767u) / kFull);
        }
    }
    return image;
}

const std::array<QImage, int(MediaKind::Count)> &textureCache()
{
    static const std::array<QImage, int(MediaKind::Count)> cache = [] {
        std::array<QImage, int(MediaKind::Count)> out;
        for (int m = int(MediaKind::Solid); m < int(MediaKind::Count); ++m)
            out[std::size_t(m)] = makeMediaTexture(MediaKind(m));
        return out;
    }();
    return cache;
}

// White ARGB image whose alpha channel is the texture. Only the alpha is
// used (painted with CompositionMode_DestinationIn), so the colour is
// irrelevant, but it must be premultiplied white to stay valid.
const QImage &textureBrushImage(MediaKind media)
{
    static std::array<QImage, int(MediaKind::Count)> cache;
    QImage &image = cache[std::size_t(media)];
    if (image.isNull()) {
        const QImage alpha = mediaTexture(media);
        image = QImage(alpha.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter p(&image);
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.drawImage(0, 0, alpha);
    }
    return image;
}

// Colour * texture * mask for `r`, ready to be drawn at r.topLeft().
QImage composeTile(const QImage &mask, MediaKind media, Rgb color, const QRect &r)
{
    QImage tile(r.size(), QImage::Format_ARGB32_Premultiplied);
    tile.fill(Qt::transparent);
    QPainter p(&tile);
    p.fillRect(tile.rect(), color.toQColor());
    if (media != MediaKind::Solid) {
        QBrush texture(textureBrushImage(media));
        texture.setTransform(QTransform::fromTranslate(-r.x(), -r.y()));
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.fillRect(tile.rect(), texture);
    }
    p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
    p.drawImage(0, 0, mask, r.x(), r.y(), r.width(), r.height());
    return tile;
}

// ---- freehand stroke engine ----------------------------------------------

struct StrokeState {
    bool active = false;
    BrushKind kind = BrushKind::Regular;
    MediaKind media = MediaKind::Solid;
    Rgb color;
    int size = 1;
    QPointF last;
    QImage *target = nullptr;
    QImage base;  // pre-stroke image
    QImage mask;  // accumulated coverage, ARGB32_Premultiplied
};

StrokeState gStroke;

MediaKind brushMedia(BrushKind kind)
{
    switch (kind) {
    case BrushKind::Oil: return MediaKind::Oil;
    case BrushKind::Crayon: return MediaKind::Crayon;
    case BrushKind::Marker: return MediaKind::Marker;
    case BrushKind::NaturalPencil: return MediaKind::NaturalPencil;
    case BrushKind::Watercolor: return MediaKind::Watercolor;
    default: return MediaKind::Solid;
    }
}

QRect segmentBounds(const StrokeState &s, QPointF p0, QPointF p1)
{
    const double pad = s.size + 2.0;
    const double x0 = std::min(p0.x(), p1.x()) - pad;
    const double y0 = std::min(p0.y(), p1.y()) - pad;
    const double x1 = std::max(p0.x(), p1.x()) + pad;
    const double y1 = std::max(p0.y(), p1.y()) + pad;
    return QRectF(QPointF(x0, y0), QPointF(x1, y1)).toAlignedRect().intersected(s.mask.rect());
}

void composite(StrokeState &s, const QRect &r)
{
    if (r.isEmpty() || !s.target)
        return;
    QPainter p(s.target);
    p.setClipRect(r);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawImage(r.topLeft(), s.base, r);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    const QImage tile = composeTile(s.mask, s.media, s.color, r);
    p.drawImage(r.topLeft(), tile);
}

void strokeSegment(QPointF p0, QPointF p1)
{
    StrokeState &s = gStroke;
    if (!s.active || !s.target)
        return;

    const QRect bounds = segmentBounds(s, p0, p1);
    if (bounds.isEmpty())
        return;

    {
        QPainter mp(&s.mask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        switch (s.kind) {
        case BrushKind::Calligraphy1:
        case BrushKind::Calligraphy2: {
            // 45 degrees for calligraphy 1, 135 for calligraphy 2. Use an
            // exact constant so the nib is identical on every platform.
            const double sign = s.kind == BrushKind::Calligraphy1 ? 1.0 : -1.0;
            const double nx = sign * kSqrtHalf * s.size / 2.0;
            const double ny = -kSqrtHalf * s.size / 2.0;
            QPolygonF quad;
            quad << p0 + QPointF(nx, ny) << p1 + QPointF(nx, ny)
                 << p1 - QPointF(nx, ny) << p0 - QPointF(nx, ny);
            mp.setPen(QPen(Qt::white, 1));
            mp.setBrush(Qt::white);
            mp.drawPolygon(quad);
            break;
        }
        case BrushKind::Marker: {
            QPen pen(Qt::white, s.size, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
            mp.setPen(pen);
            mp.setBrush(Qt::NoBrush);
            mp.drawLine(p0, p1);
            break;
        }
        case BrushKind::Watercolor: {
            // Soft round nib stamped along the segment.
            const double dx = p1.x() - p0.x();
            const double dy = p1.y() - p0.y();
            const double r = s.size / 2.0;
            const double d = std::sqrt(dx * dx + dy * dy);
            const double step = std::max(1.0, r / 3.0);
            const int n = int(d / step) + 1;
            mp.setPen(Qt::NoPen);
            for (int i = 0; i <= n; ++i) {
                const double t = n ? double(i) / n : 0.0;
                const double x = p0.x() + dx * t;
                const double y = p0.y() + dy * t;
                QRadialGradient gradient(x, y, r);
                gradient.setColorAt(0.0, QColor(255, 255, 255, 255));
                gradient.setColorAt(0.7, QColor(255, 255, 255, 230));
                gradient.setColorAt(1.0, QColor(255, 255, 255, 0));
                mp.setBrush(gradient);
                mp.drawEllipse(QPointF(x, y), r, r);
            }
            break;
        }
        default: {
            QPen pen(Qt::white, s.size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            mp.setPen(pen);
            mp.setBrush(Qt::NoBrush);
            mp.drawLine(p0, p1);
            break;
        }
        }
    }

    composite(s, bounds);
}

} // namespace

// ---- PRNG-backed texture helpers -----------------------------------------

QImage mediaTexture(MediaKind media)
{
    if (media == MediaKind::None || media == MediaKind::Count)
        return {};
    return textureCache()[std::size_t(media)];
}

// ---- freehand stroke -----------------------------------------------------

void brushStrokeBegin(QImage &target, BrushKind kind, Rgb color, int size, QPointF at)
{
    if (target.isNull())
        return;
    StrokeState &s = gStroke;
    s.active = true;
    s.kind = kind;
    s.media = brushMedia(kind);
    s.color = color;
    s.size = std::max(1, size);
    s.last = at;
    s.target = &target;
    s.base = target.copy();
    s.mask = QImage(target.size(), QImage::Format_ARGB32_Premultiplied);
    s.mask.fill(Qt::transparent);
    strokeSegment(at, at);
}

void brushStrokeTo(QPointF at, double pressure)
{
    Q_UNUSED(pressure);
    StrokeState &s = gStroke;
    if (!s.active)
        return;
    strokeSegment(s.last, at);
    s.last = at;
}

void brushStrokeEnd()
{
    StrokeState &s = gStroke;
    s.active = false;
    s.target = nullptr;
    s.base = QImage();
    s.mask = QImage();
}

bool brushStrokeActive()
{
    return gStroke.active;
}

// ---- media on paths ------------------------------------------------------

void mediaStrokePath(QPainter &painter, MediaKind media, Rgb color, int size,
                     const QPainterPath &path, bool closed)
{
    Q_UNUSED(closed);
    if (media == MediaKind::None || media == MediaKind::Count || !painter.isActive())
        return;
    if (media == MediaKind::Solid) {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(QPen(color.toQColor(), std::max(1, size), Qt::SolidLine,
                            Qt::RoundCap, Qt::MiterJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
        painter.restore();
        return;
    }

    // Artistic media: a fatter skeletal stroke, textured afterwards.
    const int width = media == MediaKind::NaturalPencil ? std::max(2, size)
                                                       : std::max(4, size * 2);
    QPaintDevice *device = painter.device();
    if (!device)
        return;
    QImage mask(device->width(), device->height(), QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);
    {
        QPainter mp(&mask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        mp.setPen(QPen(Qt::white, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        mp.setBrush(Qt::NoBrush);
        mp.drawPath(path);
    }

    const QRect r = path.boundingRect()
                        .adjusted(-width - 2, -width - 2, width + 2, width + 2)
                        .toAlignedRect()
                        .intersected(mask.rect());
    if (r.isEmpty())
        return;
    const QImage tile = composeTile(mask, media, color, r);

    painter.save();
    painter.setWorldTransform(QTransform());
    painter.drawImage(r.topLeft(), tile);
    painter.restore();
}

void mediaFillPath(QPainter &painter, MediaKind media, Rgb color, int size,
                   const QPainterPath &path)
{
    Q_UNUSED(size);
    if (media == MediaKind::None || media == MediaKind::Count || !painter.isActive())
        return;

    QPainterPath filled = path;
    filled.setFillRule(Qt::WindingFill);

    if (media == MediaKind::Solid) {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color.toQColor());
        painter.drawPath(filled);
        painter.restore();
        return;
    }

    QPaintDevice *device = painter.device();
    if (!device)
        return;
    QImage mask(device->width(), device->height(), QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);
    {
        QPainter mp(&mask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        mp.setPen(Qt::NoPen);
        mp.setBrush(Qt::white);
        mp.drawPath(filled);
    }

    const QRect r = filled.boundingRect().adjusted(-2, -2, 2, 2).toAlignedRect().intersected(mask.rect());
    if (r.isEmpty())
        return;
    const QImage tile = composeTile(mask, media, color, r);

    painter.save();
    painter.setWorldTransform(QTransform());
    painter.drawImage(r.topLeft(), tile);
    painter.restore();
}

// ---- previews ------------------------------------------------------------

QImage brushPreview(BrushKind kind, int width, int height)
{
    if (width <= 0 || height <= 0)
        return {};
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);

    const int size = kind == BrushKind::Airbrush  ? 8
        : (kind == BrushKind::Calligraphy1 || kind == BrushKind::Calligraphy2) ? 6
        : kind == BrushKind::Regular ? 4
                                    : 8;
    const Rgb color(0.15, 0.15, 0.15);

    if (kind == BrushKind::Airbrush) {
        Pcg32 rng(5);
        for (int i = 0; i < 40; ++i) {
            const double t = i / 39.0;
            const double x = 4 + t * (width - 8);
            const double y = height / 2.0 + std::sin(t * 2 * kPi) * height / 4;
            for (int j = 0; j < 6; ++j) {
                const int dx = rng.range(9) - 4;
                const int dy = rng.range(9) - 4;
                if (dx * dx + dy * dy > 16)
                    continue;
                const int px = int(x) + dx;
                const int py = int(y) + dy;
                if (px >= 0 && py >= 0 && px < width && py < height)
                    reinterpret_cast<QRgb *>(image.scanLine(py))[px] = 0xFF262626;
            }
        }
        return image;
    }

    brushStrokeBegin(image, kind, color, size, QPointF(6, height / 2.0));
    for (int i = 1; i <= 30; ++i) {
        const double t = i / 30.0;
        const double x = 6 + t * (width - 12);
        const double y = height / 2.0 + std::sin(t * 2 * kPi) * height / 4;
        brushStrokeTo(QPointF(x, y));
    }
    brushStrokeEnd();
    return image;
}

} // namespace lp
