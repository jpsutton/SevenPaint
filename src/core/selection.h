// Floating selection data and operations (CImgWnd selection / CImgBrush).
#pragma once

#include "types.h"

#include <QImage>
#include <QRect>

namespace lp {

class Editor;

struct Selection {
    bool active = false;
    bool floating = false;
    QRect rect;
    QImage pixels;      // ARGB32_Premultiplied lifted pixels
    QImage mask;        // Alpha8 for free-form selections; null = rectangle
    bool fromPaste = false;
    bool holeMade = false;
};

// Selection operations. They live here rather than on Selection so they can
// drive undo, redraw and the editor's signals.
void selClear(Editor &ed, bool commit);
void selCommit(Editor &ed);
void selSelectAll(Editor &ed);
void selInvert(Editor &ed);
void selDelete(Editor &ed);
void selLift(Editor &ed);
void selFromImage(Editor &ed, const QImage &image, int x, int y);
QImage selGetPixels(Editor &ed);           // current selection or whole image
bool selHit(Editor &ed, QPointF imagePos);
void selRectInCanvas(Editor &ed, QRectF *out);
void selApplyTransform(Editor &ed, SelOp op);
void selDraw(Editor &ed, QPainter &painter);

} // namespace lp
