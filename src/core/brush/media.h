// Artistic media: brush strokes, shape outline/fill, textures.
#pragma once

#include "types.h"

#include <QImage>
#include <QPainterPath>

class QPainter;

namespace lp {

void brushStrokeBegin(BrushKind kind, Rgb color, int size, QPointF at);
void brushStrokeTo(QPointF at, double pressure);
void brushStrokeEnd();
void brushAirbrushTick();

void mediaStrokePath(QPainter &painter, MediaKind media, Rgb color, int size,
                     const QPainterPath &path, bool closed);
void mediaFillPath(QPainter &painter, MediaKind media, Rgb color, int size,
                   const QPainterPath &path);

QImage mediaTexture(MediaKind media);
QImage brushPreview(BrushKind kind, int width, int height);

} // namespace lp
