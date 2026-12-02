// Abstract tool contract. Tools are owned by ToolManager and receive input in
// image coordinates, never Qt event types.
#pragma once

#include "input.h"
#include "types.h"

#include <QImage>
#include <QPainter>
#include <QPointF>
#include <QString>

#include <algorithm>
#include <cstdlib>

namespace lp {

class Editor;

// Shared pixel-nib helpers (legacy tools.c plot_square / plot_line). They
// write straight into an ARGB32_Premultiplied image, like the cairo code did.
namespace toolpixels {

inline void plotSquare(QImage &image, int cx, int cy, int size, QRgb color,
                       bool replaceOnly = false, QRgb match = 0)
{
    if (image.isNull() || size < 1)
        return;
    const int x0 = cx - (size - 1) / 2;
    const int y0 = cy - (size - 1) / 2;
    const int xa = std::max(0, x0);
    const int ya = std::max(0, y0);
    const int xb = std::min(image.width(), x0 + size);
    const int yb = std::min(image.height(), y0 + size);
    for (int y = ya; y < yb; ++y) {
        QRgb *row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = xa; x < xb; ++x) {
            if (!replaceOnly || row[x] == match)
                row[x] = color;
        }
    }
}

// Bresenham line with a square nib (legacy DrawImgLine).
inline void plotLine(QImage &image, int x0, int y0, int x1, int y1, int size,
                     QRgb color, bool replaceOnly = false, QRgb match = 0)
{
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int e = dx + dy;
    for (;;) {
        plotSquare(image, x0, y0, size, color, replaceOnly, match);
        if (x0 == x1 && y0 == y1)
            break;
        const int e2 = 2 * e;
        if (e2 >= dy) {
            e += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            e += dx;
            y0 += sy;
        }
    }
}

} // namespace toolpixels

class Tool {
public:
    virtual ~Tool() = default;

    void setEditor(Editor *editor) { m_editor = editor; }
    Editor *editor() const { return m_editor; }

    virtual void press(const PointerEvent &) {}
    virtual void motion(const PointerEvent &) {}
    virtual void release(const PointerEvent &) {}
    virtual bool key(const KeyEvent &) { return false; }
    virtual void inputMethod(const QString &commit, const QString &preedit)
    {
        Q_UNUSED(commit);
        Q_UNUSED(preedit);
    }
    virtual void cancel() {}
    virtual void commitPending() {}
    virtual void drawOverlay(QPainter &, const ViewTransform &) {}
    virtual CursorKind cursorAt(QPointF imagePos)
    {
        Q_UNUSED(imagePos);
        return CursorKind::Cross;
    }
    virtual bool transformLive(SelOp)
    {
        return false;
    }

protected:
    Editor *m_editor = nullptr;
};

} // namespace lp
