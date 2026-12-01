#include "rulers.h"

#include "canvasview.h"

#include <QPainter>

#include <cmath>

namespace lp {

RulerWidget::RulerWidget(Qt::Orientation orientation, CanvasView *canvas, QWidget *parent)
    : QWidget(parent)
    , m_orientation(orientation)
    , m_canvas(canvas)
{
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void RulerWidget::paintEvent(QPaintEvent *)
{
    if (!m_canvas)
        return;

    QPainter painter(this);
    painter.fillRect(rect(), palette().window());

    const ViewTransform t = m_canvas->viewTransform();
    const bool horizontal = m_orientation == Qt::Horizontal;
    const int length = horizontal ? width() : height();

    // Major ticks target 100 device px in image space, clamped to 60..160 px.
    double major = 100.0;
    while (major * t.zoom < 60.0)
        major *= 2.0;
    while (major * t.zoom > 160.0)
        major /= 2.0;
    const double minor = major / 10.0;

    const double origin = horizontal ? t.origin.x() : t.origin.y();
    const double first = std::floor((0.0 - origin) / t.zoom / minor) * minor;
    const double last = (length - origin) / t.zoom;

    painter.setPen(palette().color(QPalette::WindowText));
    QFont font = painter.font();
    font.setPointSizeF(7.0);
    painter.setFont(font);

    for (double v = first; v <= last; v += minor) {
        const double pos = std::round(origin + v * t.zoom) + 0.5;
        if (pos < 0 || pos > length)
            continue;
        const int index = int(std::lround(v / minor));
        const bool isMajor = index % 10 == 0;
        const bool isHalf = index % 5 == 0;
        const int len = isMajor ? 8 : (isHalf ? 5 : 3);
        if (horizontal)
            painter.drawLine(QPointF(pos, height() - len), QPointF(pos, height()));
        else
            painter.drawLine(QPointF(width() - len, pos), QPointF(width(), pos));

        if (isMajor && v >= 0) {
            const QString label = QString::number(int(std::lround(v)));
            if (horizontal) {
                painter.drawText(QPointF(pos + 2, height() - 9), label);
            } else {
                painter.save();
                painter.translate(width() - 9, pos + 2);
                painter.rotate(-90);
                painter.drawText(QPointF(0, 0), label);
                painter.restore();
            }
        }
    }

    const QPoint mouse = m_canvas->mouseImagePos();
    if (mouse.x() >= 0) {
        painter.setPen(QColor(0xD0, 0x20, 0x20));
        const double pos = std::round(origin + (horizontal ? mouse.x() : mouse.y()) * t.zoom) + 0.5;
        if (horizontal)
            painter.drawLine(QPointF(pos, 0), QPointF(pos, height()));
        else
            painter.drawLine(QPointF(0, pos), QPointF(width(), pos));
    }
}

} // namespace lp
