#include "selection.h"

#include "editor.h"
#include "imageops.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace lp {

namespace {

QImage premultiplied(const QImage &image)
{
    if (image.format() == QImage::Format_ARGB32_Premultiplied)
        return image;
    return image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

QRect selectionRect(const Selection &s)
{
    return QRect(s.rect.topLeft(), QSize(qMax(1, s.rect.width()), qMax(1, s.rect.height())));
}

// Erase the selected area of the canvas to colour 2, honouring the mask.
void eraseArea(Editor &ed)
{
    const Selection &s = ed.selection;
    QPainter painter(&ed.document.image);
    const QColor color = ed.state.color2.toQColor();
    if (s.mask.isNull()) {
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(selectionRect(s), color);
        return;
    }
    // Source through an A8 mask: colour where the mask is set, the old pixels
    // where it is not. SourceOver with a mask-shaped colour layer gives exactly
    // that blend.
    QImage layer(s.mask.size(), QImage::Format_ARGB32_Premultiplied);
    layer.fill(color);
    {
        QPainter lp(&layer);
        lp.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        lp.drawImage(0, 0, s.mask);
    }
    painter.drawImage(s.rect.topLeft(), layer);
}

// Copy the canvas pixels under the selection; outside a free-form mask the
// result is transparent.
QImage grabPixels(Editor &ed)
{
    const Selection &s = ed.selection;
    const QRect r = selectionRect(s);
    QImage out(r.size(), QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    QPainter painter(&out);
    painter.drawImage(-r.x(), -r.y(), ed.document.image);
    if (!s.mask.isNull()) {
        painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        painter.drawImage(0, 0, s.mask);
    }
    return out;
}

// Floating pixels as they will land: stretched to the selection rect, and with
// colour 2 knocked out when "Transparent selection" is on.
QImage floatingRender(Editor &ed)
{
    const Selection &s = ed.selection;
    const QSize size(qMax(1, s.rect.width()), qMax(1, s.rect.height()));
    QImage out(size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    if (s.pixels.isNull())
        return out;
    {
        QPainter painter(&out);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter.drawImage(QRect(QPoint(0, 0), size), s.pixels, s.pixels.rect());
    }
    if (ed.state.transparentSelection) {
        const QRgb key = rgbToPx(ed.state.color2);
        for (int y = 0; y < out.height(); ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
            for (int x = 0; x < out.width(); ++x) {
                if (line[x] == key)
                    line[x] = 0;
            }
        }
    }
    return out;
}

void stampFloating(Editor &ed)
{
    const QImage rendered = floatingRender(ed);
    QPainter painter(&ed.document.image);
    painter.drawImage(ed.selection.rect.topLeft(), rendered);
}

void notifySelection(Editor &ed)
{
    ed.requestRedraw();
    ed.notifyUiState();
    ed.notifyStatus();
    ed.thumbnailDirty();
}

} // namespace

void selClear(Editor &ed, bool commit)
{
    if (commit)
        selCommit(ed);
    ed.selection = Selection();
    notifySelection(ed);
}

void selCommit(Editor &ed)
{
    const Selection &s = ed.selection;
    if (s.active && s.floating && !s.pixels.isNull())
        stampFloating(ed);
    if (ed.undoStack.hasPending())
        ed.undoCommit();
}

void selSelectAll(Editor &ed)
{
    ed.toolCommitPending();
    selClear(ed, true);
    if (ed.state.tool != ToolId::SelectRect && ed.state.tool != ToolId::SelectFree)
        ed.toolSelect(ToolId::SelectRect);
    ed.selection.active = true;
    ed.selection.rect = ed.document.rect();
    ed.requestRedraw();
    ed.notifyStatus();
    ed.notifyUiState();
}

void selInvert(Editor &ed)
{
    Selection &s = ed.selection;
    if (!s.active || s.floating) {
        if (s.floating)
            selClear(ed, true);
        else
            selSelectAll(ed);
        return;
    }
    QImage mask(ed.document.image.size(), QImage::Format_Alpha8);
    mask.fill(255);
    {
        QPainter painter(&mask);
        painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
        if (!s.mask.isNull())
            painter.drawImage(s.rect.topLeft(), s.mask);
        else
            painter.fillRect(s.rect, Qt::black);
    }
    s.mask = mask;
    s.rect = ed.document.rect();
    ed.requestRedraw();
    ed.notifyStatus();
    ed.notifyUiState();
}

void selDelete(Editor &ed)
{
    Selection &s = ed.selection;
    if (!s.active)
        return;
    if (s.floating) {
        // Drop the floating pixels; the hole (if any) stays.
        s.pixels = QImage();
        s.floating = false;
        if (ed.undoStack.hasPending())
            ed.undoCommit();
    } else {
        ed.undoBegin();
        eraseArea(ed);
        ed.undoCommit();
    }
    selClear(ed, false);
}

void selLift(Editor &ed)
{
    Selection &s = ed.selection;
    if (!s.active || s.floating)
        return;
    if (!ed.undoStack.hasPending())
        ed.undoBegin();
    s.pixels = grabPixels(ed);
    s.floating = true;
    if (!s.fromPaste && !s.holeMade) {
        eraseArea(ed);
        s.holeMade = true;
    }
    ed.requestRedraw();
    ed.notifyStatus();
}

void selFromImage(Editor &ed, const QImage &image, int x, int y)
{
    ed.toolCommitPending();
    selClear(ed, true);

    const int w = image.width();
    const int h = image.height();
    // CImgWnd::PasteImageClip: grow the canvas when the pasted image is larger.
    if (x + w > ed.document.width() || y + h > ed.document.height()) {
        const int nw = std::max(ed.document.width(), x + w);
        const int nh = std::max(ed.document.height(), y + h);
        const QImage before = ed.document.image.copy();
        QImage grown = newImage(nw, nh, ed.state.color2);
        {
            QPainter painter(&grown);
            painter.drawImage(0, 0, ed.document.image);
        }
        ed.document.image = grown;
        ed.imageSizeChanged();
        ed.imageChanged(QRect());
        ed.thumbnailDirty();
        ed.statusChanged();
        ed.undoPushFull(before);
    }

    Selection &s = ed.selection;
    s.active = true;
    s.floating = true;
    s.fromPaste = true;
    s.rect = QRect(x, y, w, h);
    s.pixels = premultiplied(image).copy();
    ed.undoBegin();
    ed.requestRedraw();
    ed.notifyStatus();
    ed.notifyUiState();
}

QImage selGetPixels(Editor &ed)
{
    const Selection &s = ed.selection;
    if (!s.active)
        return premultiplied(ed.document.image).copy();
    if (s.floating) {
        const QImage rendered = floatingRender(ed);
        if (s.mask.isNull())
            return rendered;
        QImage out(selectionRect(s).size(), QImage::Format_ARGB32_Premultiplied);
        out.fill(Qt::white);
        QPainter painter(&out);
        painter.drawImage(0, 0, rendered);
        return out;
    }
    const QImage grabbed = grabPixels(ed);
    QImage out(selectionRect(s).size(), QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::white);
    QPainter painter(&out);
    painter.drawImage(0, 0, grabbed);
    return out;
}

bool selHit(Editor &ed, QPointF imagePos)
{
    const Selection &s = ed.selection;
    const QRectF r(s.rect);
    return s.active && imagePos.x() >= r.left() && imagePos.y() >= r.top()
        && imagePos.x() < r.right() && imagePos.y() < r.bottom();
}

void selRectInCanvas(Editor &ed, QRectF *out)
{
    if (!out)
        return;
    const QRectF image = ed.selection.active ? QRectF(ed.selection.rect)
                                            : QRectF(ed.document.rect());
    *out = ed.view.transform.imageRectToWidget(image);
}

void selApplyTransform(Editor &ed, SelOp op)
{
    if (!ed.selection.active)
        return;
    selLift(ed);
    Selection &s = ed.selection;
    if (s.pixels.isNull())
        return;

    // Bake any stretching first.
    const QSize target(qMax(1, s.rect.width()), qMax(1, s.rect.height()));
    if (s.pixels.size() != target)
        s.pixels = s.pixels.scaled(target, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    QImage next;
    switch (op) {
    case SelOp::RotateRight: next = rotateImage(s.pixels, 1); break;
    case SelOp::RotateLeft: next = rotateImage(s.pixels, 3); break;
    case SelOp::Rotate180: next = rotateImage(s.pixels, 2); break;
    case SelOp::FlipH: next = flipImage(s.pixels, true); break;
    case SelOp::FlipV: next = flipImage(s.pixels, false); break;
    case SelOp::Invert:
        invertImage(s.pixels);
        break;
    }
    if (!next.isNull()) {
        s.pixels = next;
        s.rect.setSize(next.size());
    }
    ed.requestRedraw();
    ed.notifyStatus();
}

void selDraw(Editor &ed, QPainter &painter)
{
    const Selection &s = ed.selection;
    if (!s.active || !s.floating || s.pixels.isNull())
        return;
    const QImage rendered = floatingRender(ed);
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.drawImage(s.rect.topLeft(), rendered);
    painter.restore();
}

} // namespace lp
