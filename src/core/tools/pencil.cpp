#include "pencil.h"

#include "editor.h"
#include "imageops.h"
#include "toolmanager.h"

#include <QRect>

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

int PencilTool::nibSize() const
{
    const Editor *ed = editor();
    return ed ? std::max(1, ed->tools().currentSize()) : 1;
}

QRgb PencilTool::strokeColor() const
{
    const Editor *ed = editor();
    if (!ed)
        return 0xFF000000u;
    return rgbToPx(m_button == Button::Right ? ed->state.color2 : ed->state.color1);
}

void PencilTool::plot(const QPoint &from, const QPoint &to)
{
    Editor *ed = editor();
    if (!ed)
        return;
    const int size = nibSize();
    toolpixels::plotLine(ed->document.image, from.x(), from.y(), to.x(), to.y(),
                         size, strokeColor());
    ed->requestRedraw(segmentRect(from, to, size));
}

void PencilTool::press(const PointerEvent &e)
{
    Editor *ed = editor();
    if (!ed || ed->document.image.isNull() || m_down || e.clickCount == 2)
        return;
    m_down = true;
    m_button = e.button;
    m_last = toPixel(e.imagePos);
    ed->undoBegin();
    plot(m_last, m_last);
}

void PencilTool::motion(const PointerEvent &e)
{
    if (!m_down)
        return;
    const QPoint p = toPixel(e.imagePos);
    plot(m_last, p);
    m_last = p;
}

void PencilTool::release(const PointerEvent &)
{
    if (!m_down)
        return;
    m_down = false;
    if (Editor *ed = editor()) {
        ed->undoCommit();
        ed->thumbnailDirty();
    }
}

bool PencilTool::key(const KeyEvent &e)
{
    if (m_down && e.key == Key::Escape) {
        cancel();
        return true;
    }
    return false;
}

void PencilTool::cancel()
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

CursorKind PencilTool::cursorAt(QPointF)
{
    return CursorKind::Pencil;
}

std::unique_ptr<Tool> makePencilTool()
{
    return std::make_unique<PencilTool>();
}

} // namespace lp
