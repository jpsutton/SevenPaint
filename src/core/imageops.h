// Pure image operations. No undo, no signals: Editor wraps these and records
// history. Keeping them pure makes them easy to compare against goldens.
#pragma once

#include "types.h"

#include <QImage>
#include <QRect>

namespace lp {

QImage newImage(int w, int h, Rgb fill);
QImage copyImage(const QImage &src);

QImage rotateImage(const QImage &src, int quarterTurns);  // 1 = 90 right
QImage flipImage(const QImage &src, bool horizontal);
void invertImage(QImage &image);
QImage stretchSkewImage(const QImage &src, int newW, int newH,
                        double skewXDeg, double skewYDeg,
                        Rgb background, bool transparentBackground);
QImage cropImage(const QImage &src, const QRect &rect, Rgb fill);
QImage resizeCanvasImage(const QImage &src, int w, int h, Rgb fill);

// Black-and-white threshold (CImageAttr): 50% luminance, opaque output.
void monochromeImage(QImage &image);

QRgb rgbToPx(Rgb color);
Rgb pxToRgb(QRgb pixel);

} // namespace lp
