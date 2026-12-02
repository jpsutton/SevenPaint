#include "picker.h"

#include "editor.h"
#include "imageops.h"

#include <QRectF>

#include <cmath>

namespace lp {

Rgb PickerTool::pickAt(const QPointF &pos) const
{
    const Editor *ed = editor();
    if (!ed || ed->document.image.isNull())
        return Rgb(0, 0, 0);
    const QImage &image = ed->document.image;
    const int x = int(std::floor(pos.x()));
    const int y = int(std::floor(pos.y()));
    if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
        return ed->state.color1;
    return pxToRgb(image.pixel(x, y));
}

void PickerTool::press(const PointerEvent &e)
{
    if (e.clickCount == 2)
        return;
    m_hover = e.imagePos;
    m_button = e.button;
    m_picked = pickAt(e.imagePos);
    m_active = true;
}

void PickerTool::motion(const PointerEvent &e)
{
    m_hover = e.imagePos;
    if (m_active)
        m_picked = pickAt(e.imagePos);
}

void PickerTool::release(const PointerEvent &e)
{
    if (!m_active)
        return;
    m_active = false;
    Editor *ed = editor();
    if (!ed)
        return;
    m_picked = pickAt(e.imagePos);
    ed->setColor(m_button == Button::Right ? 2 : 1, m_picked);
    // CPickColorTool::OnEndDrag: return to the tool that was active before.
    const ToolId prev = ed->state.previousTool;
    ed->toolSelect(prev == ToolId::Picker ? ToolId::Pencil : prev);
}

void PickerTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (!m_active)
        return;
    const QPointF w = view.imageToWidget(m_hover);
    const QRectF r(std::floor(w.x()) + 12.5, std::floor(w.y()) + 12.5, 22, 22);
    painter.save();
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(m_picked.toQColor());
    painter.drawRect(r);
    painter.restore();
}

CursorKind PickerTool::cursorAt(QPointF)
{
    return CursorKind::Picker;
}

std::unique_ptr<Tool> makePickerTool()
{
    return std::make_unique<PickerTool>();
}

} // namespace lp
