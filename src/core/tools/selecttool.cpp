#include "selecttool.h"

#include "editor.h"
#include "selection.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>
#include <cmath>

namespace lp {

namespace {

QPointF handlePos(const QRectF &r, int i)
{
    const double xs[] = { r.left(), r.center().x(), r.right(), r.right(),
                          r.right(), r.center().x(), r.left(), r.left() };
    const double ys[] = { r.top(), r.top(), r.top(), r.center().y(),
                          r.bottom(), r.bottom(), r.bottom(), r.center().y() };
    return { xs[i], ys[i] };
}

// r in image coordinates; returns handle 0..7, 8 inside, -1 outside.
int trackerHit(const QRectF &r, const QPointF &p, double zoom)
{
    const double tol = 4 / zoom;
    for (int i = 0; i < 8; ++i) {
        const QPointF h = handlePos(r, i);
        if (std::fabs(p.x() - h.x()) <= tol && std::fabs(p.y() - h.y()) <= tol)
            return i;
    }
    if (p.x() >= r.left() && p.y() >= r.top() && p.x() <= r.right() && p.y() <= r.bottom())
        return 8;
    return -1;
}

QRectF trackerApply(int h, QRectF r, double dx, double dy)
{
    double x0 = r.left(), y0 = r.top(), x1 = r.right(), y1 = r.bottom();
    switch (h) {
    case 0: x0 += dx; y0 += dy; break;
    case 1: y0 += dy; break;
    case 2: x1 += dx; y0 += dy; break;
    case 3: x1 += dx; break;
    case 4: x1 += dx; y1 += dy; break;
    case 5: y1 += dy; break;
    case 6: x0 += dx; y1 += dy; break;
    case 7: x0 += dx; break;
    case 8: x0 += dx; x1 += dx; y0 += dy; y1 += dy; break;
    }
    return QRectF(x0, y0, x1 - x0, y1 - y0);
}

QRectF rectNorm(QRectF r)
{
    if (r.width() < 0) {
        r.moveLeft(r.left() + r.width());
        r.setWidth(-r.width());
    }
    if (r.height() < 0) {
        r.moveTop(r.top() + r.height());
        r.setHeight(-r.height());
    }
    return r;
}

void drawTracker(QPainter &painter, const QRectF &widgetRect, bool handles)
{
    const QRectF r(std::floor(widgetRect.left()) - 0.5, std::floor(widgetRect.top()) - 0.5,
                   std::floor(widgetRect.right()) - std::floor(widgetRect.left()) + 1,
                   std::floor(widgetRect.bottom()) - std::floor(widgetRect.top()) + 1);
    painter.save();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::white, 1));
    painter.drawRect(r);
    QPen dash(QColor(51, 102, 204), 1, Qt::DashLine);
    dash.setDashPattern({ 3, 3 });
    painter.setPen(dash);
    painter.drawRect(r);
    if (handles) {
        painter.setPen(QPen(QColor(84, 102, 128), 1));
        for (int i = 0; i < 8; ++i) {
            const QPointF h = handlePos(widgetRect, i);
            const QRectF box(std::floor(h.x()) - 2.5, std::floor(h.y()) - 2.5, 5, 5);
            painter.fillRect(box, Qt::white);
            painter.drawRect(box);
        }
    }
    painter.restore();
}

} // namespace

double SelectTool::zoom() const
{
    if (!m_editor)
        return 1.0;
    const double z = m_editor->view.transform.zoom;
    return z > 0 ? z : 1.0;
}

void SelectTool::press(const PointerEvent &e)
{
    if (!m_editor || e.clickCount == 2)
        return;

    const QPointF pos = e.imagePos;
    if (e.button == Button::Right) {
        m_editor->contextMenuRequested(pos);
        return;
    }

    const bool shift = e.mods.testFlag(Mod::Shift);
    const bool ctrl = e.mods.testFlag(Mod::Control);
    Selection &s = m_editor->selection;
    const int w = m_editor->document.width();
    const int h = m_editor->document.height();

    const QRectF sr(s.rect);
    const int hit = s.active ? trackerHit(sr, pos, zoom()) : -1;
    if (hit >= 0 && hit < 8) {
        selLift(*m_editor);
        m_mode = Mode::Size;
        m_handle = hit;
        m_r0 = sr;
        m_px = pos.x();
        m_py = pos.y();
        return;
    }
    if (hit == 8) {
        if (ctrl) {
            if (s.floating) {
                // Ctrl-drag of a floating selection leaves a copy behind.
                const QImage keep = s.pixels;
                selCommit(*m_editor);
                m_editor->undoBegin();
                s.pixels = keep;
                s.floating = true;
                s.fromPaste = true;
            } else {
                s.fromPaste = true;  // copy: no hole
                selLift(*m_editor);
            }
        } else {
            selLift(*m_editor);
        }
        m_mode = Mode::Move;
        m_r0 = sr;
        m_px = pos.x();
        m_py = pos.y();
        m_smear = shift;
        return;
    }

    selClear(*m_editor, true);
    if (m_kind == Kind::Rect) {
        m_mode = Mode::Create;
        m_x0 = m_x1 = std::clamp(std::floor(pos.x()), 0.0, double(w));
        m_y0 = m_y1 = std::clamp(std::floor(pos.y()), 0.0, double(h));
    } else {
        m_mode = Mode::Free;
        m_free.clear();
        m_free.append(pos);
    }
}

void SelectTool::motion(const PointerEvent &e)
{
    if (!m_editor)
        return;
    const QPointF pos = e.imagePos;
    Selection &s = m_editor->selection;

    switch (m_mode) {
    case Mode::Create:
        m_x1 = std::clamp(std::floor(pos.x()), 0.0, double(m_editor->document.width()));
        m_y1 = std::clamp(std::floor(pos.y()), 0.0, double(m_editor->document.height()));
        m_editor->requestRedraw();
        break;
    case Mode::Free:
        m_free.append(pos);
        m_editor->requestRedraw();
        break;
    case Mode::Move:
        if (m_smear) {
            // Shift-drag stamps copies along the way.
            const QImage keep = s.pixels;
            selCommit(*m_editor);
            m_editor->undoBegin();
            s.pixels = keep;
            s.floating = true;
        }
        s.rect.moveTopLeft(QPoint(int(std::lround(m_r0.left() + pos.x() - m_px)),
                                  int(std::lround(m_r0.top() + pos.y() - m_py))));
        m_editor->requestRedraw();
        break;
    case Mode::Size: {
        QRectF r = trackerApply(m_handle, m_r0, std::round(pos.x() - m_px),
                                std::round(pos.y() - m_py));
        r = rectNorm(r);
        s.rect = QRect(int(r.x()), int(r.y()), std::max(1, int(r.width())),
                       std::max(1, int(r.height())));
        m_editor->requestRedraw();
        break;
    }
    case Mode::None:
        break;
    }
}

void SelectTool::release(const PointerEvent &)
{
    if (!m_editor)
        return;
    Selection &s = m_editor->selection;

    if (m_mode == Mode::Create) {
        m_mode = Mode::None;
        const int x0 = int(std::min(m_x0, m_x1));
        const int y0 = int(std::min(m_y0, m_y1));
        const int x1 = int(std::max(m_x0, m_x1));
        const int y1 = int(std::max(m_y0, m_y1));
        if (x1 - x0 >= 1 && y1 - y0 >= 1) {
            s.active = true;
            s.rect = QRect(x0, y0, x1 - x0, y1 - y0);
        }
        m_editor->requestRedraw();
        m_editor->notifyUiState();
    } else if (m_mode == Mode::Free) {
        m_mode = Mode::None;
        finishFree();
    } else {
        m_mode = Mode::None;
        m_editor->thumbnailDirty();
    }
    m_editor->notifyStatus();
}

void SelectTool::finishFree()
{
    if (!m_editor)
        return;
    const int n = m_free.size();
    if (n < 3)
        return;

    double a = 1e9, b = 1e9, c = -1e9, d = -1e9;
    for (const QPointF &p : m_free) {
        a = std::min(a, p.x());
        b = std::min(b, p.y());
        c = std::max(c, p.x());
        d = std::max(d, p.y());
    }
    const int w = m_editor->document.width();
    const int h = m_editor->document.height();
    const int x0 = std::clamp(int(std::floor(a)), 0, w);
    const int y0 = std::clamp(int(std::floor(b)), 0, h);
    const int x1 = std::clamp(int(std::ceil(c)) + 1, 0, w);
    const int y1 = std::clamp(int(std::ceil(d)) + 1, 0, h);
    if (x1 - x0 < 1 || y1 - y0 < 1)
        return;

    // Alpha8 mask, filled with the winding rule and no antialiasing, then
    // stroked with a 1 px pen - the sequence of the legacy select tool.
    QImage mask(x1 - x0, y1 - y0, QImage::Format_Alpha8);
    mask.fill(0);
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const QPointF offset(0.5 - x0, 0.5 - y0);
    path.moveTo(m_free[0] + offset);
    for (int i = 1; i < n; ++i)
        path.lineTo(m_free[i] + offset);
    path.closeSubpath();

    QPainter painter(&mask);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(QPen(Qt::white, 1));
    painter.setBrush(Qt::white);
    painter.drawPath(path);

    Selection &s = m_editor->selection;
    s.active = true;
    s.rect = QRect(x0, y0, x1 - x0, y1 - y0);
    s.mask = mask;
    m_editor->requestRedraw();
    m_editor->notifyUiState();
    m_editor->notifyStatus();
}

bool SelectTool::key(const KeyEvent &e)
{
    if (!m_editor)
        return false;

    if (e.key == Key::Escape) {
        if (m_mode != Mode::None) {
            cancel();
            return true;
        }
        if (m_editor->selection.active) {
            selClear(*m_editor, true);
            return true;
        }
        return false;
    }

    int dx = 0, dy = 0;
    switch (e.key) {
    case Key::Left: dx = -1; break;
    case Key::Right: dx = 1; break;
    case Key::Up: dy = -1; break;
    case Key::Down: dy = 1; break;
    default: return false;
    }
    if (e.mods.testFlag(Mod::Control))
        return false;
    Selection &s = m_editor->selection;
    if (s.active) {
        selLift(*m_editor);
        s.rect.translate(dx, dy);
        m_editor->requestRedraw();
        return true;
    }
    return false;
}

void SelectTool::cancel()
{
    // Mirrors tool_cancel(): only an in-progress creation is dropped.
    if (m_mode == Mode::Create || m_mode == Mode::Free)
        m_mode = Mode::None;
    if (m_editor)
        m_editor->requestRedraw();
}

void SelectTool::commitPending()
{
    if (m_editor && m_editor->selection.active)
        selClear(*m_editor, true);
}

void SelectTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (!m_editor)
        return;
    painter.save();
    if (m_mode == Mode::Create) {
        const QRectF r = rectNorm(QRectF(QPointF(m_x0, m_y0), QPointF(m_x1, m_y1)));
        drawTracker(painter, view.imageRectToWidget(r), false);
    } else if (m_mode == Mode::Free && m_free.size() >= 2) {
        QPainterPath path;
        path.moveTo(view.imageToWidget(m_free[0]));
        for (int i = 1; i < m_free.size(); ++i)
            path.lineTo(view.imageToWidget(m_free[i]));
        QPen pen(Qt::black, 1, Qt::DashLine);
        pen.setDashPattern({ 2, 2 });
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    } else if (m_editor->selection.active) {
        drawTracker(painter, view.imageRectToWidget(QRectF(m_editor->selection.rect)), true);
    }
    painter.restore();
}

CursorKind SelectTool::cursorAt(QPointF imagePos)
{
    if (!m_editor)
        return CursorKind::Cross;
    const Selection &s = m_editor->selection;
    if (!s.active)
        return CursorKind::Cross;
    switch (trackerHit(QRectF(s.rect), imagePos, zoom())) {
    case 0: case 4: return CursorKind::ResizeNWSE;
    case 2: case 6: return CursorKind::ResizeNESW;
    case 3: case 7: return CursorKind::ResizeEW;
    case 1: case 5: return CursorKind::ResizeNS;
    case 8: return CursorKind::Move;
    default: return CursorKind::Cross;
    }
}

bool SelectTool::transformLive(SelOp)
{
    return false;
}

} // namespace lp
