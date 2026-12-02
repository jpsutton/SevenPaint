#include "thumbnail.h"

#include "canvasview.h"
#include "core/editor.h"

#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

namespace lp {

ThumbnailWindow::ThumbnailWindow(Editor *editor, CanvasView *canvas, QWidget *parent)
    : QWidget(parent, Qt::Tool)
    , m_editor(editor)
    , m_canvas(canvas)
{
    setWindowTitle(QStringLiteral("Thumbnail"));
    resize(220, 180);
    connect(m_editor, &Editor::imageChanged, this, qOverload<>(&QWidget::update));
    connect(m_editor, &Editor::imageSizeChanged, this, qOverload<>(&QWidget::update));
    connect(m_canvas, &CanvasView::viewChanged, this, qOverload<>(&QWidget::update));
}

QRect ThumbnailWindow::imageRect() const
{
    if (!m_editor || m_editor->document.image.isNull())
        return {};
    const QSize image = m_editor->document.image.size();
    const QSize area = size() - QSize(8, 8);
    const QSize scaled = image.scaled(area, Qt::KeepAspectRatio);
    return QRect(QPoint((width() - scaled.width()) / 2, (height() - scaled.height()) / 2), scaled);
}

QRect ThumbnailWindow::visibleRect() const
{
    const QRect target = imageRect();
    const QRectF visible = m_canvas->viewInfo().visibleImageRect;
    const QRectF image = m_editor->document.rect();
    if (image.isEmpty())
        return target;
    const double sx = target.width() / image.width();
    const double sy = target.height() / image.height();
    return QRectF(target.x() + visible.x() * sx, target.y() + visible.y() * sy,
                  visible.width() * sx, visible.height() * sy)
        .toAlignedRect();
}

void ThumbnailWindow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().window());
    if (!m_editor || m_editor->document.image.isNull())
        return;
    const QRect target = imageRect();
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(target, m_editor->document.image);
    painter.setPen(QPen(QColor(0xD0, 0x20, 0x20), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(visibleRect());
}

void ThumbnailWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        scrollTo(event->position().toPoint());
}

void ThumbnailWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton)
        scrollTo(event->position().toPoint());
}

void ThumbnailWindow::scrollTo(const QPoint &widgetPos)
{
    const QRect target = imageRect();
    if (target.isEmpty() || !m_editor)
        return;
    const QPointF imagePos(
        (widgetPos.x() - target.x()) * double(m_editor->document.width()) / target.width(),
        (widgetPos.y() - target.y()) * double(m_editor->document.height()) / target.height());
    m_canvas->centerOnImagePoint(imagePos);
    update();
}

void ThumbnailWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}

} // namespace lp
