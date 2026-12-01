#include "shapetool.h"

#include "brush/media.h"
#include "editor.h"
#include "shapes/shapepath.h"

#include <QPainter>
#include <QPen>
#include <QTransform>

#include <algorithm>
#include <cmath>

namespace lp {
namespace {

constexpr double Pi = 3.14159265358979323846;

QPointF handlePos(const QRectF &r, int i)
{
    const double xs[] = { r.x(), r.x() + r.width() / 2, r.x() + r.width(), r.x() + r.width(),
                          r.x() + r.width(), r.x() + r.width() / 2, r.x(), r.x() };
    const double ys[] = { r.y(), r.y(), r.y(), r.y() + r.height() / 2, r.y() + r.height(),
                          r.y() + r.height(), r.y() + r.height(), r.y() + r.height() / 2 };
    return QPointF(xs[i], ys[i]);
}

QRectF trackerApply(int handle, const QRectF &r0, double dx, double dy)
{
    double x0 = r0.x(), y0 = r0.y(), x1 = r0.x() + r0.width(), y1 = r0.y() + r0.height();
    switch (handle) {
    case 0: x0 += dx; y0 += dy; break;
    case 1: y0 += dy; break;
    case 2: x1 += dx; y0 += dy; break;
    case 3: x1 += dx; break;
    case 4: x1 += dx; y1 += dy; break;
    case 5: y1 += dy; break;
    case 6: x0 += dx; y1 += dy; break;
    case 7: x0 += dx; break;
    case 8: x0 += dx; x1 += dx; y0 += dy; y1 += dy; break;
    default: break;
    }
    return QRectF(x0, y0, x1 - x0, y1 - y0);
}

QRectF rectNorm(QRectF r)
{
    if (r.width() < 0) {
        r.moveLeft(r.x() + r.width());
        r.setWidth(-r.width());
    }
    if (r.height() < 0) {
        r.moveTop(r.y() + r.height());
        r.setHeight(-r.height());
    }
    return r;
}

// CImgTool::AdjustPointsForConstraint: 45 degree snap, integer positions.
QPointF constrainPoint(QPointF anchor, QPointF p, bool angles)
{
    const double dx = p.x() - anchor.x();
    const double dy = p.y() - anchor.y();
    if (angles) {
        double a = std::atan2(dy, dx);
        const double d = std::hypot(dx, dy);
        a = std::round(a / (Pi / 4)) * (Pi / 4);
        return QPointF(anchor.x() + std::round(std::cos(a) * d),
                       anchor.y() + std::round(std::sin(a) * d));
    }
    const double m = std::max(std::abs(dx), std::abs(dy));
    return QPointF(anchor.x() + (dx < 0 ? -m : m), anchor.y() + (dy < 0 ? -m : m));
}

void drawTracker(QPainter &painter, const ViewTransform &view, const QRectF &r, bool handles)
{
    const QPointF a = view.imageToWidget(r.topLeft());
    const QPointF b = view.imageToWidget(r.bottomRight());
    const double x0 = std::floor(a.x()), y0 = std::floor(a.y());
    const double x1 = std::floor(b.x()), y1 = std::floor(b.y());
    const QRectF wr(x0 - 0.5, y0 - 0.5, x1 - x0 + 1, y1 - y0 + 1);

    painter.save();
    painter.setBrush(Qt::NoBrush);
    QPen pen(Qt::white, 1);
    pen.setCosmetic(true);
    painter.setPen(pen);
    painter.drawRect(wr);

    QPen dashed(QColor::fromRgbF(0.2, 0.4, 0.8), 1, Qt::CustomDashLine);
    dashed.setDashPattern({ 3, 3 });
    dashed.setCosmetic(true);
    painter.setPen(dashed);
    painter.drawRect(wr);

    if (handles) {
        const QRectF w(x0, y0, x1 - x0, y1 - y0);
        for (int i = 0; i < 8; ++i) {
            const QPointF h = handlePos(w, i);
            const QRectF hr(std::floor(h.x()) - 2.5, std::floor(h.y()) - 2.5, 5, 5);
            painter.fillRect(hr, Qt::white);
            QPen outline(QColor::fromRgbF(0.33, 0.4, 0.5), 1);
            outline.setCosmetic(true);
            painter.setPen(outline);
            painter.drawRect(hr);
        }
    }
    painter.restore();
}

} // namespace

double ShapeTool::zoom() const
{
    const double z = m_editor ? m_editor->view.transform.zoom : 1.0;
    return z > 0 ? z : 1.0;
}

int ShapeTool::shapeSize() const
{
    return m_editor ? m_editor->state.sizePx[int(ToolId::Shape)] : 1;
}

bool ShapeTool::isPointShape() const
{
    return m_kind == ShapeKind::Line || m_kind == ShapeKind::Curve
        || m_kind == ShapeKind::Polygon;
}

QRectF ShapeTool::shapeBBox() const
{
    if (!isPointShape()) {
        const double w = m_x1 - m_x0, h = m_y1 - m_y0;
        if (m_rot & 1) {
            const double cx = (m_x0 + m_x1) / 2, cy = (m_y0 + m_y1) / 2;
            return rectNorm(QRectF(cx - h / 2, cy - w / 2, h, w));
        }
        return rectNorm(QRectF(m_x0, m_y0, w, h));
    }
    if (m_pts.isEmpty())
        return QRectF();
    double a = m_pts[0].x(), b = m_pts[0].y();
    double c = a, d = b;
    for (const QPointF &p : m_pts) {
        a = std::min(a, p.x());
        b = std::min(b, p.y());
        c = std::max(c, p.x());
        d = std::max(d, p.y());
    }
    return QRectF(a, b, c - a, d - b);
}

QPainterPath ShapeTool::imagePath() const
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const int size = shapeSize();
    const double o = (size & 1) ? 0.5 : 0.0;   // pixel-centre alignment, odd widths

    if (m_kind == ShapeKind::Line) {
        if (m_pts.size() < 2)
            return path;
        path.moveTo(m_pts[0] + QPointF(o, o));
        path.lineTo(m_pts[1] + QPointF(o, o));
        return path;
    }
    if (m_kind == ShapeKind::Curve) {
        if (m_pts.size() < 2)
            return path;
        path.moveTo(m_pts[0] + QPointF(o, o));
        if (m_pts.size() >= 4)
            path.cubicTo(m_pts[1] + QPointF(o, o), m_pts[2] + QPointF(o, o),
                         m_pts[3] + QPointF(o, o));
        else
            path.lineTo(m_pts[1] + QPointF(o, o));
        return path;
    }
    if (m_kind == ShapeKind::Polygon) {
        for (int i = 0; i < m_pts.size(); ++i) {
            if (i == 0)
                path.moveTo(m_pts[i] + QPointF(o, o));
            else
                path.lineTo(m_pts[i] + QPointF(o, o));
        }
        if (m_closedPoly)
            path.closeSubpath();
        return path;
    }

    const QPainterPath base = shapePath(m_kind, QPointF(m_x0, m_y0), QPointF(m_x1, m_y1));
    const double cx = (m_x0 + m_x1) / 2, cy = (m_y0 + m_y1) / 2;
    QTransform t;
    t.translate(cx + o, cy + o);
    t.rotate(m_rot * 90);
    t.translate(-cx, -cy);
    return t.map(base);
}

void ShapeTool::render()
{
    if (!m_active || m_base.isNull() || !m_editor)
        return;
    QImage &image = m_editor->document.image;
    if (image.size() != m_base.size())
        return;

    {
        QPainter restore(&image);
        restore.setCompositionMode(QPainter::CompositionMode_Source);
        if (m_lastDirty.isNull()) {
            restore.drawImage(0, 0, m_base);
        } else {
            restore.drawImage(m_lastDirty, m_base, m_lastDirty);
        }
    }

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, m_editor->state.antialias);

    const QPainterPath path = imagePath();
    const int size = shapeSize();
    const QRect dirty = path.boundingRect()
                            .adjusted(-size - 8, -size - 8, size + 8, size + 8)
                            .toAlignedRect()
                            .united(m_lastDirty)
                            .intersected(image.rect());
    m_lastDirty = dirty;

    const bool open = m_kind == ShapeKind::Line || m_kind == ShapeKind::Curve
        || (m_kind == ShapeKind::Polygon && !m_closedPoly);
    const Rgb outlineColor = m_swap ? m_editor->state.color2 : m_editor->state.color1;
    const Rgb fillColor = m_swap ? m_editor->state.color1 : m_editor->state.color2;

    if (!open && m_editor->state.fill != MediaKind::None) {
        if (m_editor->state.fill == MediaKind::Solid)
            painter.fillPath(path, fillColor.toQColor());
        else
            mediaFillPath(painter, m_editor->state.fill, fillColor, size, path);
    }

    MediaKind outline = m_editor->state.outline;
    if (open && outline == MediaKind::None)
        outline = MediaKind::Solid;
    if (outline == MediaKind::Solid) {
        QPen pen(outlineColor.toQColor(), size, Qt::SolidLine, Qt::RoundCap, Qt::MiterJoin);
        pen.setMiterLimit(5);   // cairo miter limit 10 / 2
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    } else if (outline != MediaKind::None) {
        mediaStrokePath(painter, outline, outlineColor, size, path, !open);
    }
    painter.end();

    m_editor->requestRedraw();
}

void ShapeTool::commit()
{
    if (!m_active)
        return;
    render();
    m_active = false;
    m_creating = false;
    m_handle = -1;
    m_editor->undoCommit();
    m_editor->notifyStatus();
    m_editor->requestRedraw();
    m_base = QImage();
    m_lastDirty = QRect();
}

void ShapeTool::cancelShape()
{
    if (!m_active)
        return;
    if (!m_base.isNull() && m_editor)
        m_editor->document.image = m_base;
    m_editor->undoCancel();
    m_active = false;
    m_creating = false;
    m_handle = -1;
    m_down = false;
    m_base = QImage();
    m_lastDirty = QRect();
    m_editor->requestRedraw();
}

void ShapeTool::refresh()
{
    if (m_active)
        render();
}

void ShapeTool::press(const PointerEvent &e)
{
    if (!m_editor)
        return;
    const QPointF pos = e.imagePos;
    const int px = int(std::floor(pos.x())), py = int(std::floor(pos.y()));

    // polygon in progress: every click adds a vertex, double-click closes it
    if (m_active && m_creating && m_kind == ShapeKind::Polygon) {
        if (e.clickCount == 2) {
            m_closedPoly = true;
            m_creating = false;
            render();
            return;
        }
        if (m_pts.size() < MaxPoints - 1)
            m_pts.append(QPointF(px, py));
        m_down = true;
        render();
        return;
    }
    // curve bends
    if (m_active && m_kind == ShapeKind::Curve && m_curveStage > 0) {
        m_down = true;
        if (m_curveStage == 1) {
            m_pts[1] = m_pts[2] = QPointF(px, py);
        } else {
            m_pts[2] = QPointF(px, py);
        }
        render();
        return;
    }
    if (e.clickCount == 2)
        return;

    m_down = true;
    m_dragStart = pos;

    if (m_active) {
        const QRectF b = shapeBBox();
        if (m_kind == ShapeKind::Line) {
            const double tol = 4 / zoom();
            for (int i = 0; i < 2 && i < m_pts.size(); ++i) {
                if (std::abs(pos.x() - m_pts[i].x()) <= tol
                    && std::abs(pos.y() - m_pts[i].y()) <= tol) {
                    m_handle = 10 + i;
                    return;
                }
            }
        }
        const double pad = 2 / zoom();
        const int h = hitTracker(QRectF(b.x() - pad, b.y() - pad,
                                       b.width() + 2 * pad, b.height() + 2 * pad), pos);
        if (h >= 0) {
            m_handle = h;
            m_r0 = b;
            m_pts0 = m_pts;
            return;
        }
        commit();
    }

    m_editor->undoBegin();
    m_active = true;
    m_creating = true;
    m_kind = m_editor->state.shapeKind;
    m_rot = 0;
    m_swap = e.button == Button::Right;
    m_closedPoly = false;
    m_curveStage = 0;
    m_handle = -1;
    m_x0 = m_x1 = px;
    m_y0 = m_y1 = py;
    m_pts.clear();
    m_pts0.clear();
    if (isPointShape())
        m_pts = { QPointF(px, py), QPointF(px, py) };
    m_base = m_editor->document.image.copy();
}

void ShapeTool::motion(const PointerEvent &e)
{
    if (!m_editor)
        return;
    const QPointF pos = e.imagePos;
    const int px = int(std::floor(pos.x())), py = int(std::floor(pos.y()));
    const bool shift = e.mods.testFlag(Mod::Shift);

    if (!m_down) {
        if (m_active && m_creating && m_kind == ShapeKind::Polygon && !m_pts.isEmpty()) {
            m_pts.last() = QPointF(px, py);   // rubber band from the last vertex
        }
        return;
    }

    if (!m_active)
        return;

    if (m_creating) {
        QPointF target(px, py);
        if (isPointShape()) {
            const int k = m_kind == ShapeKind::Polygon ? m_pts.size() - 1 : 1;
            QPointF anchor = m_pts[std::max(0, k - 1)];
            if (m_kind == ShapeKind::Curve)
                anchor = m_pts[0];
            if (shift)
                target = constrainPoint(anchor, target, true);
            if (m_kind == ShapeKind::Polygon)
                m_pts.last() = target;
            else
                m_pts[1] = target;
        } else {
            if (shift)
                target = constrainPoint(QPointF(m_x0, m_y0), target, false);
            m_x1 = target.x();
            m_y1 = target.y();
        }
        render();
    } else if (m_kind == ShapeKind::Curve && m_curveStage > 0) {
        if (m_curveStage == 1)
            m_pts[1] = m_pts[2] = QPointF(px, py);
        else
            m_pts[2] = QPointF(px, py);
        render();
    } else if (m_handle >= 10) {
        QPointF target(px, py);
        if (shift)
            target = constrainPoint(m_pts[11 - m_handle], target, true);
        m_pts[m_handle - 10] = target;
        render();
    } else if (m_handle >= 0) {
        QRectF r = trackerApply(m_handle, m_r0,
                                std::round(pos.x() - m_dragStart.x()),
                                std::round(pos.y() - m_dragStart.y()));
        if (m_handle != 8) {
            if (r.width() < 0)
                r.setWidth(0);
            if (r.height() < 0)
                r.setHeight(0);
        }
        setBBox(m_r0, r);
        render();
    }
}

void ShapeTool::release(const PointerEvent &e)
{
    Q_UNUSED(e);
    if (!m_down)
        return;
    m_down = false;
    if (!m_active || !m_editor)
        return;

    if (m_creating) {
        if (m_kind == ShapeKind::Polygon) {
            const int n = m_pts.size();
            if (n >= 3 && std::abs(m_pts[n - 1].x() - m_pts[0].x()) <= 3 / zoom() + 1
                && std::abs(m_pts[n - 1].y() - m_pts[0].y()) <= 3 / zoom() + 1) {
                m_pts.removeLast();
                m_closedPoly = true;
                m_creating = false;
                render();
            } else if (n < MaxPoints - 1) {
                m_pts.append(m_pts.last());   // start the next segment
            }
            m_editor->notifyStatus();
            return;
        }
        if (m_kind == ShapeKind::Curve) {
            // turn the dragged line into a bezier awaiting two bends
            const QPointF p0 = m_pts[0];
            const QPointF p1 = m_pts[1];
            m_pts.resize(4);
            m_pts[3] = p1;
            m_pts[1] = p0;
            m_pts[2] = p1;
            m_curveStage = 1;
            m_creating = false;
            render();
            m_editor->notifyStatus();
            return;
        }
        m_creating = false;
        const QRectF b = shapeBBox();
        if (b.width() < 1 && b.height() < 1) {
            cancelShape();
            m_editor->notifyStatus();
            return;
        }
        render();
    } else if (m_kind == ShapeKind::Curve && m_curveStage > 0) {
        ++m_curveStage;
        if (m_curveStage > 2) {
            m_curveStage = 0;
            commit();
        }
    }
    m_handle = -1;
    m_editor->notifyStatus();
}

bool ShapeTool::key(const KeyEvent &e)
{
    if (e.key == Key::Escape) {
        if (m_down) {
            cancel();
            return true;
        }
        if (m_active) {
            if (m_creating && m_kind == ShapeKind::Polygon && m_pts.size() > 2) {
                m_pts.removeLast();
                m_creating = false;
                render();
            }
            commit();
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

    if (m_active && !m_creating) {
        const QRectF b = shapeBBox();
        m_pts0 = m_pts;
        setBBox(b, QRectF(b.x() + dx, b.y() + dy, b.width(), b.height()));
        render();
        return true;
    }
    return false;
}

void ShapeTool::cancel()
{
    if (m_active && m_creating)
        cancelShape();
    m_down = false;
}

void ShapeTool::commitPending()
{
    if (m_active)
        commit();
}

bool ShapeTool::transformLive(SelOp op)
{
    if (op == SelOp::Invert)
        return false;
    return shapeTransform(op);
}

bool ShapeTool::shapeTransform(SelOp op)
{
    if (!m_active || m_creating)
        return false;
    const QRectF b = shapeBBox();
    const double cx = b.x() + b.width() / 2, cy = b.y() + b.height() / 2;

    if (isPointShape()) {
        for (QPointF &pt : m_pts) {
            const double x = pt.x() - cx, y = pt.y() - cy;
            double nx = x, ny = y;
            switch (op) {
            case SelOp::RotateRight: nx = -y; ny = x; break;
            case SelOp::RotateLeft: nx = y; ny = -x; break;
            case SelOp::Rotate180: nx = -x; ny = -y; break;
            case SelOp::FlipH: nx = -x; break;
            case SelOp::FlipV: ny = -y; break;
            case SelOp::Invert: return false;
            }
            pt = QPointF(cx + nx, cy + ny);
        }
    } else {
        switch (op) {
        case SelOp::RotateRight: m_rot = (m_rot + 1) & 3; break;
        case SelOp::RotateLeft: m_rot = (m_rot + 3) & 3; break;
        case SelOp::Rotate180: m_rot = (m_rot + 2) & 3; break;
        case SelOp::FlipH:
            if (m_rot & 1) std::swap(m_y0, m_y1);
            else std::swap(m_x0, m_x1);
            break;
        case SelOp::FlipV:
            if (m_rot & 1) std::swap(m_x0, m_x1);
            else std::swap(m_y0, m_y1);
            break;
        case SelOp::Invert: return false;
        }
    }
    render();
    return true;
}

void ShapeTool::setBBox(const QRectF &r0, const QRectF &r)
{
    if (isPointShape()) {
        for (int i = 0; i < m_pts.size() && i < m_pts0.size(); ++i) {
            const double u = r0.width() ? (m_pts0[i].x() - r0.x()) / r0.width() : 0;
            const double v = r0.height() ? (m_pts0[i].y() - r0.y()) / r0.height() : 0;
            m_pts[i] = QPointF(r.x() + u * r.width(), r.y() + v * r.height());
        }
        return;
    }
    if (m_rot & 1) {
        const double cx = r.x() + r.width() / 2, cy = r.y() + r.height() / 2;
        const bool fx = m_x1 < m_x0, fy = m_y1 < m_y0;
        const double hw = std::abs(r.height()) / 2, hh = std::abs(r.width()) / 2;
        m_x0 = cx - (fx ? -hw : hw);
        m_x1 = cx + (fx ? -hw : hw);
        m_y0 = cy - (fy ? -hh : hh);
        m_y1 = cy + (fy ? -hh : hh);
        return;
    }
    const bool fx = m_x1 < m_x0, fy = m_y1 < m_y0;
    m_x0 = fx ? r.x() + r.width() : r.x();
    m_x1 = fx ? r.x() : r.x() + r.width();
    m_y0 = fy ? r.y() + r.height() : r.y();
    m_y1 = fy ? r.y() : r.y() + r.height();
}

int ShapeTool::hitTracker(const QRectF &r, QPointF p) const
{
    const double tol = 4 / zoom();
    for (int i = 0; i < 8; ++i) {
        const QPointF h = handlePos(r, i);
        if (std::abs(p.x() - h.x()) <= tol && std::abs(p.y() - h.y()) <= tol)
            return i;
    }
    if (p.x() >= r.x() && p.y() >= r.y() && p.x() <= r.x() + r.width()
        && p.y() <= r.y() + r.height())
        return 8;
    return -1;
}

void ShapeTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (m_active && !m_creating) {
        if (m_kind == ShapeKind::Line) {
            for (int i = 0; i < 2 && i < m_pts.size(); ++i) {
                const QPointF w = view.imageToWidget(m_pts[i] + QPointF(0.5, 0.5));
                const QRectF hr(std::floor(w.x()) - 2.5, std::floor(w.y()) - 2.5, 5, 5);
                painter.fillRect(hr, Qt::white);
                QPen pen(QColor::fromRgbF(0.33, 0.4, 0.5), 1);
                pen.setCosmetic(true);
                painter.setPen(pen);
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(hr);
            }
        } else if (!(m_kind == ShapeKind::Curve && m_curveStage > 0)) {
            drawTracker(painter, view, shapeBBox(), true);
        }
    }
}

CursorKind ShapeTool::cursorAt(QPointF imagePos)
{
    if (!m_active || m_creating)
        return CursorKind::Cross;
    switch (hitTracker(shapeBBox(), imagePos)) {
    case 8: return CursorKind::Move;
    case 0: case 4: return CursorKind::ResizeNWSE;
    case 2: case 6: return CursorKind::ResizeNESW;
    case 3: case 7: return CursorKind::ResizeEW;
    case 1: case 5: return CursorKind::ResizeNS;
    default: return CursorKind::Cross;
    }
}

} // namespace lp
