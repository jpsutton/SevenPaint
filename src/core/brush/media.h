// Artistic media: brush strokes, shape outline/fill and procedural textures.
//
// A freehand stroke accumulates coverage into a per-stroke mask and
// recomposites from the pre-stroke base after every segment, so translucent
// media (marker, watercolour) do not build up within one stroke.
#pragma once

#include "types.h"

#include <QImage>
#include <QPainterPath>
#include <QPointF>

class QPainter;

namespace lp {

// ---- freehand stroke engine ----------------------------------------------
// target must be Format_ARGB32_Premultiplied. The engine edits it in place.
void brushStrokeBegin(QImage &target, BrushKind kind, Rgb color, int size, QPointF at);
void brushStrokeTo(QPointF at, double pressure = 1.0);
void brushStrokeEnd();
bool brushStrokeActive();

// ---- media on paths (shape outline / fill) --------------------------------
void mediaStrokePath(QPainter &painter, MediaKind media, Rgb color, int size,
                     const QPainterPath &path, bool closed);
void mediaFillPath(QPainter &painter, MediaKind media, Rgb color, int size,
                   const QPainterPath &path);

// ---- textures and previews -----------------------------------------------
// 256x256 Alpha8 texture for the medium; null for MediaKind::None.
QImage mediaTexture(MediaKind media);
// Gallery preview of a brush, drawn with the real engine on white.
QImage brushPreview(BrushKind kind, int width, int height);

} // namespace lp
