#include "selection.h"
#include "editor.h"

#include <QPainter>

namespace lp {

void selClear(Editor &ed, bool)
{
    ed.selection = Selection();
    ed.notifyUiState();
    ed.requestRedraw();
}

void selCommit(Editor &ed)
{
    Q_UNUSED(ed);
}

void selSelectAll(Editor &ed)
{
    ed.selection = Selection();
    ed.selection.active = true;
    ed.selection.rect = ed.document.rect();
    ed.notifyUiState();
    ed.requestRedraw();
}

void selInvert(Editor &ed)
{
    Q_UNUSED(ed);
}

void selDelete(Editor &ed)
{
    Q_UNUSED(ed);
}

void selLift(Editor &ed)
{
    Q_UNUSED(ed);
}

void selFromImage(Editor &ed, const QImage &image, int x, int y)
{
    ed.selection = Selection();
    ed.selection.active = true;
    ed.selection.floating = true;
    ed.selection.fromPaste = true;
    ed.selection.pixels = image;
    ed.selection.rect = QRect(QPoint(x, y), image.size());
    ed.notifyUiState();
    ed.requestRedraw();
}

QImage selGetPixels(Editor &ed)
{
    if (ed.selection.active && !ed.selection.pixels.isNull())
        return ed.selection.pixels;
    return ed.document.image;
}

bool selHit(Editor &ed, QPointF imagePos)
{
    return ed.selection.active && ed.selection.rect.contains(imagePos.toPoint());
}

void selRectInCanvas(Editor &ed, QRectF *out)
{
    if (out)
        *out = ed.selection.active ? QRectF(ed.selection.rect) : QRectF(ed.document.rect());
}

void selApplyTransform(Editor &ed, SelOp op)
{
    if (!ed.selection.active || ed.selection.pixels.isNull())
        return;
    QImage &p = ed.selection.pixels;
    switch (op) {
    case SelOp::RotateRight: p = p.transformed(QTransform().rotate(90), Qt::FastTransformation); break;
    case SelOp::RotateLeft: p = p.transformed(QTransform().rotate(-90), Qt::FastTransformation); break;
    case SelOp::Rotate180: p = p.transformed(QTransform().rotate(180), Qt::FastTransformation); break;
    case SelOp::FlipH: p = p.mirrored(true, false); break;
    case SelOp::FlipV: p = p.mirrored(false, true); break;
    case SelOp::Invert: p.invertPixels(); break;
    }
    ed.selection.rect.setSize(p.size());
    ed.notifyUiState();
    ed.requestRedraw();
}

void selDraw(Editor &ed, QPainter &painter)
{
    if (!ed.selection.active)
        return;
    QPen pen(QColor(0, 0, 0), 1, Qt::DashLine);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(ed.selection.rect);
}

} // namespace lp
