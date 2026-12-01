#include "brushtool.h"

#include "brush/media.h"
#include "editor.h"

#include <QPen>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lp {

namespace {
constexpr double kSqrtHalf = 0.70710678118654752440;
constexpr int kAirbrushIntervalMs = 15;
} // namespace

BrushTool::BrushTool()
{
    m_airTimer.setInterval(kAirbrushIntervalMs);
    QObject::connect(&m_airTimer, &QTimer::timeout, [this] { tickAirbrush(); });
}

BrushTool::~BrushTool()
{
    m_airTimer.stop();
}

BrushKind BrushTool::kind() const
{
    const Editor *ed = editor();
    return ed ? ed->state.brushKind : BrushKind::Regular;
}

int BrushTool::strokeSize() const
{
    const Editor *ed = editor();
    if (!ed)
        return 1;
    return std::max(1, ed->state.brushSizePx[int(kind())]);
}

Rgb BrushTool::strokeColor() const
{
    const Editor *ed = editor();
    if (!ed)
        return Rgb(0, 0, 0);
    return m_button == Button::Right ? ed->state.color2 : ed->state.color1;
}

void BrushTool::press(const PointerEvent &e)
{
    Editor *ed = editor();
    if (!ed || ed->document.image.isNull() || m_down)
        return;

    m_down = true;
    m_button = e.button;
    m_kind = kind();
    m_color = strokeColor();
    m_hover = e.imagePos;
    m_base = ed->document.image;
    ed->undoBegin();

    if (m_kind == BrushKind::Airbrush) {
        m_air.center = e.imagePos;
        m_air.diameter = airbrushDiameter(strokeSize());
        // Deterministic per-stroke seed from the press position.
        std::uint64_t seed = 0x9E3779B97F4A7C15ull;
        seed ^= std::uint64_t(std::int64_t(std::floor(e.imagePos.x()))) * 0x100000001B3ull;
        seed ^= std::uint64_t(std::int64_t(std::floor(e.imagePos.y()))) * 0xC2B2AE3D27D4EB4Full;
        m_air.rng.seed(seed, 0xda3e39cb94b95bdbull);
        tickAirbrush();
        m_airTimer.start();
    } else {
        brushStrokeBegin(ed->document.image, m_kind, m_color, strokeSize(), e.imagePos);
    }
}

void BrushTool::motion(const PointerEvent &e)
{
    m_hover = e.imagePos;
    if (!m_down)
        return;
    if (m_kind == BrushKind::Airbrush) {
        m_air.center = e.imagePos;
        tickAirbrush();
    } else {
        brushStrokeTo(e.imagePos);
    }
}

void BrushTool::release(const PointerEvent &)
{
    if (!m_down)
        return;
    m_airTimer.stop();
    if (m_kind != BrushKind::Airbrush)
        brushStrokeEnd();
    m_down = false;

    if (Editor *ed = editor()) {
        ed->undoCommit();
        ed->markDirty();
        ed->requestRedraw();
    }
}

void BrushTool::cancel()
{
    m_airTimer.stop();
    if (!m_down)
        return;
    if (m_kind != BrushKind::Airbrush)
        brushStrokeEnd();
    m_down = false;

    if (Editor *ed = editor()) {
        if (!m_base.isNull()) {
            ed->document.image = m_base;
            ed->undoCancel();
            ed->requestRedraw();
        }
    }
}

void BrushTool::commitPending()
{
    // A stroke is committed on release; nothing is pending while dragging.
}

void BrushTool::tickAirbrush()
{
    Editor *ed = editor();
    if (!ed || !m_down || m_kind != BrushKind::Airbrush)
        return;
    const QRect r = airbrushTick(ed->document.image, m_air, m_color);
    if (!r.isEmpty())
        ed->requestRedraw(r);
}

void BrushTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (m_down)
        return;
    const int s = strokeSize();
    if (s * view.zoom < 3.0)
        return;

    const QPointF c = view.imageToWidget(m_hover);
    const double r = s * view.zoom / 2.0;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::black, 1));
    switch (kind()) {
    case BrushKind::Calligraphy1:
    case BrushKind::Calligraphy2: {
        const double sign = kind() == BrushKind::Calligraphy1 ? 1.0 : -1.0;
        painter.drawLine(QPointF(c.x() - sign * kSqrtHalf * r, c.y() + kSqrtHalf * r),
                         QPointF(c.x() + sign * kSqrtHalf * r, c.y() - kSqrtHalf * r));
        break;
    }
    case BrushKind::Marker:
        painter.drawRect(QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r));
        break;
    default:
        painter.drawEllipse(c, r, r);
        break;
    }
    painter.restore();
}

CursorKind BrushTool::cursorAt(QPointF)
{
    return CursorKind::Cross;
}

std::unique_ptr<Tool> makeBrushTool()
{
    return std::make_unique<BrushTool>();
}

} // namespace lp
