#include "eraser.h"

#include "editor.h"
#include "imageops.h"
#include "toolmanager.h"

#include <QRect>
#include <QRectF>

#include <algorithm>
#include <cmath>

namespace lp {

namespace {

QPoint toPixel(const QPointF &p)
{
    return QPoint(int(std::floor(p.x())), int(std::floor(p.y())));
}

QRect segmentRect(const QPoint &a, const QPoint &b, int radius)
{
    const int x0 = std::min(a.x(), b.x()) - radius;
    const int y0 = std::min(a.y(), b.y()) - radius;
    const int x1 = std::max(a.x(), b.x()) + radius;
    const int y1 = std::max(a.y(), b.y()) + radius;
    return QRect(QPoint(x0, y0), QPoint(x1, y1));
}

} // namespace

int EraserTool::nibSize() const
{
    const Editor *ed = editor();
    return ed ? std::max(1, ed->tools().currentSize()) : 1;
}

void EraserTool::plot(const QPoint &from, const QPoint &to)
{
    Editor *ed = editor();
    if (!ed)
        return;
    const int size = nibSize();
    const QRgb color = rgbToPx(ed->state.color2);
    if (m_button == Button::Right) {
        // Erase mode: only pixels that are exactly colour 1 become colour 2.
        toolpixels::plotLine(ed->document.image, from.x(), from.y(), to.x(), to.y(),
                             size, color, true, rgbToPx(ed->state.color1));
    } else {
        toolpixels::plotLine(ed->document.image, from.x(), from.y(), to.x(), to.y(),
                             size, color);
    }
    ed->requestRedraw(segmentRect(from, to, size));
}

void EraserTool::press(const PointerEvent &e)
{
    Editor *ed = editor();
    m_hover = e.imagePos;
    if (!ed || ed->document.image.isNull() || m_down || e.clickCount == 2)
        return;
    m_down = true;
    m_button = e.button;
    m_last = toPixel(e.imagePos);
    ed->undoBegin();
    plot(m_last, m_last);
}

void EraserTool::motion(const PointerEvent &e)
{
    m_hover = e.imagePos;
    if (!m_down)
        return;
    const QPoint p = toPixel(e.imagePos);
    plot(m_last, p);
    m_last = p;
}

void EraserTool::release(const PointerEvent &)
{
    if (!m_down)
        return;
    m_down = false;
    if (Editor *ed = editor()) {
        ed->undoCommit();
        ed->thumbnailDirty();
    }
}

bool EraserTool::key(const KeyEvent &e)
{
    if (m_down && e.key == Key::Escape) {
        cancel();
        return true;
    }
    return false;
}

void EraserTool::cancel()
{
    if (!m_down)
        return;
    m_down = false;
    if (Editor *ed = editor()) {
        const QImage before = ed->undoStack.takePending();
        if (!before.isNull()) {
            ed->document.image = before;
            ed->requestRedraw();
        }
    }
}

void EraserTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    Editor *ed = editor();
    if (!ed || m_hover.x() < 0 || m_hover.y() < 0)
        return;
    const int s = nibSize();
    const int x0 = int(std::floor(m_hover.x())) - (s - 1) / 2;
    const int y0 = int(std::floor(m_hover.y())) - (s - 1) / 2;
    const QPointF p0 = view.imageToWidget(QPointF(x0, y0));
    const QPointF p1 = view.imageToWidget(QPointF(x0 + s, y0 + s));
    const QRectF r(std::floor(p0.x()) + 0.5, std::floor(p0.y()) + 0.5,
                   std::floor(p1.x() - p0.x()) - 1, std::floor(p1.y() - p0.y()) - 1);
    painter.save();
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(ed->state.color2.toQColor());
    painter.drawRect(r);
    painter.restore();
}

CursorKind EraserTool::cursorAt(QPointF)
{
    return CursorKind::Cross;
}

std::unique_ptr<Tool> makeEraserTool()
{
    return std::make_unique<EraserTool>();
}

} // namespace lp
