#include "fullscreen.h"

#include "core/editor.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

namespace lp {

FullScreenView::FullScreenView(Editor *editor, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_editor(editor)
{
    setWindowTitle(QStringLiteral("Paint"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

void FullScreenView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);
    if (!m_editor || m_editor->document.image.isNull())
        return;
    const QSize image = m_editor->document.image.size();
    const double scale = qMin(1.0, qMin(width() / double(image.width()),
                                      height() / double(image.height())));
    const QSize target = image * scale;
    const QRect targetRect(QPoint((width() - target.width()) / 2,
                                  (height() - target.height()) / 2), target);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, scale < 1.0);
    painter.drawImage(targetRect, m_editor->document.image);
}

void FullScreenView::keyPressEvent(QKeyEvent *)
{
    close();
    emit closed();
}

void FullScreenView::mousePressEvent(QMouseEvent *)
{
    close();
    emit closed();
}

void FullScreenView::wheelEvent(QWheelEvent *)
{
    close();
    emit closed();
}

} // namespace lp
