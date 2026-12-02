#include "zoomtool.h"

#include "editor.h"

#include <QRectF>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace lp {

namespace {

// Legacy canvas.c zoom_presets.
constexpr double kZoomPresets[] = { 0.125, 0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8 };
constexpr int kZoomPresetCount = int(std::size(kZoomPresets));
constexpr double kZoomEps = 1e-9;

int nextPresetIndex(double zoom)
{
    int i = 0;
    while (i < kZoomPresetCount && kZoomPresets[i] <= zoom + kZoomEps)
        ++i;
    return i;
}

int previousPresetIndex(double zoom)
{
    int i = kZoomPresetCount - 1;
    while (i >= 0 && kZoomPresets[i] >= zoom - kZoomEps)
        --i;
    return i;
}

} // namespace

void ZoomTool::press(const PointerEvent &e)
{
    Editor *ed = editor();
    if (!ed || e.clickCount == 2)
        return;
    if (e.button == Button::Right) {
        const int i = previousPresetIndex(ed->state.zoom);
        if (i >= 0)
            ed->setZoom(kZoomPresets[i], e.imagePos);
    } else {
        const int i = nextPresetIndex(ed->state.zoom);
        if (i < kZoomPresetCount)
            ed->setZoom(kZoomPresets[i], e.imagePos);
    }
}

void ZoomTool::motion(const PointerEvent &e)
{
    m_hover = e.imagePos;
}

void ZoomTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    Editor *ed = editor();
    if (!ed || m_hover.x() < 0 || m_hover.y() < 0 || ed->document.image.isNull())
        return;
    const int i = nextPresetIndex(ed->state.zoom);
    if (i >= kZoomPresetCount)
        return;

    const double preset = kZoomPresets[i];
    const QSizeF page = ed->view.viewportSize.isEmpty()
        ? ed->view.visibleImageRect.size()
        : QSizeF(ed->view.viewportSize);
    if (page.isEmpty())
        return;

    const double w = ed->document.width();
    const double h = ed->document.height();
    const double vw = std::min(page.width() / preset, w);
    const double vh = std::min(page.height() / preset, h);
    if (vw <= 0 || vh <= 0)
        return;

    // CZoomTool::InvertZoomRect: the visible rect the next zoom will show.
    const double x = std::clamp(m_hover.x() - vw / 2, 0.0, w - vw);
    const double y = std::clamp(m_hover.y() - vh / 2, 0.0, h - vh);
    const QRectF r = view.imageRectToWidget(QRectF(x, y, vw, vh));

    painter.save();
    painter.setCompositionMode(QPainter::CompositionMode_Difference);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::white, 1));
    painter.drawRect(QRectF(std::floor(r.x()) + 0.5, std::floor(r.y()) + 0.5,
                            std::floor(r.width()), std::floor(r.height())));
    painter.restore();
}

CursorKind ZoomTool::cursorAt(QPointF)
{
    return CursorKind::Zoom;
}

std::unique_ptr<Tool> makeZoomTool()
{
    return std::make_unique<ZoomTool>();
}

} // namespace lp
