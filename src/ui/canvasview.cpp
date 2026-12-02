#include "canvasview.h"

#include "core/editor.h"
#include "core/selection.h"
#include "core/tools/toolmanager.h"
#include "cursors.h"
#include "rulers.h"
#include "theme.h"

#include <QContextMenuEvent>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace lp {

static constexpr int kMargin = 5;
static constexpr int kGridColors[2] = { 0xC0C0C0, 0x808080 };

CanvasView::CanvasView(Editor *editor, QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_editor(editor)
{
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_InputMethodEnabled, true);
    viewport()->setMouseTracking(true);
    viewport()->setAttribute(Qt::WA_InputMethodEnabled, true);

    setViewportMargins(22, 22, 0, 0);
    m_rulerCorner = new QWidget(this);
    m_rulerCorner->setAutoFillBackground(true);
    m_hRuler = new RulerWidget(Qt::Horizontal, this, this);
    m_vRuler = new RulerWidget(Qt::Vertical, this, this);

    connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, [this] {
        updateRulers();
        viewport()->update();
    });
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, [this] {
        updateRulers();
        viewport()->update();
    });

    if (m_editor) {
        connect(m_editor, &Editor::imageSizeChanged, this, &CanvasView::updateView);
        connect(m_editor, &Editor::imageChanged, this, [this](QRect r) {
            if (r.isNull())
                viewport()->update();
            else
                viewport()->update(viewTransform().imageRectToWidget(QRectF(r)).toAlignedRect());
        });
        connect(m_editor, &Editor::zoomRequested, this, [this](double z, QPointF anchor) {
            setZoom(z, anchor.x() < 0 ? anchor : imageToWidget(anchor));
        });
        connect(m_editor, &Editor::cursorChanged, this, &CanvasView::updateCursor);
        connect(m_editor, &Editor::uiStateChanged, this, &CanvasView::applyRulersVisibility);
    }
    applyRulersVisibility();
    updateView();
}

void CanvasView::setEditor(Editor *editor)
{
    m_editor = editor;
    updateView();
}

ViewTransform CanvasView::viewTransform() const
{
    ViewTransform t;
    t.zoom = m_zoom;
    t.origin = QPointF(kMargin - horizontalScrollBar()->value(),
                       kMargin - verticalScrollBar()->value());
    return t;
}

ViewInfo CanvasView::viewInfo() const
{
    ViewInfo info;
    info.transform = viewTransform();
    info.viewportSize = viewport()->size();
    const QRectF visible = QRectF(QPointF(0, 0), QSizeF(viewport()->size()));
    info.visibleImageRect = QRectF(widgetToImage(visible.topLeft()),
                                  widgetToImage(visible.bottomRight()));
    return info;
}

QPointF CanvasView::widgetToImage(const QPointF &p) const
{
    return viewTransform().widgetToImage(p);
}

QPointF CanvasView::imageToWidget(const QPointF &p) const
{
    return viewTransform().imageToWidget(p);
}

void CanvasView::setZoom(double zoom, QPointF anchorWidget)
{
    zoom = std::clamp(zoom, 0.125, 8.0);
    if (qFuzzyCompare(zoom, m_zoom))
        return;
    if (anchorWidget.x() < 0)
        anchorWidget = QPointF(viewport()->width() / 2.0, viewport()->height() / 2.0);
    const QPointF imageAnchor = widgetToImage(anchorWidget);
    m_zoom = zoom;
    if (m_editor)
        m_editor->state.zoom = zoom;
    updateScrollBars();

    const QPointF withoutScroll = QPointF(kMargin, kMargin) + imageAnchor * m_zoom;
    horizontalScrollBar()->setValue(int(std::lround(withoutScroll.x() - anchorWidget.x())));
    verticalScrollBar()->setValue(int(std::lround(withoutScroll.y() - anchorWidget.y())));

    viewport()->update();
    updateRulers();
    syncViewInfo();
    emit zoomChanged(m_zoom);
    emit viewChanged();
}

void CanvasView::zoomStep(int direction)
{
    static const double presets[] = { 0.125, 0.25, 0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0 };
    int index = 3;
    for (int i = 0; i < int(std::size(presets)); ++i) {
        if (presets[i] <= m_zoom + 1e-9)
            index = i;
    }
    index = std::clamp(index + (direction > 0 ? 1 : -1), 0, int(std::size(presets)) - 1);
    setZoom(presets[index]);
}

void CanvasView::updateView()
{
    updateScrollBars();
    viewport()->update();
    updateRulers();
    syncViewInfo();
    emit viewChanged();
}

void CanvasView::syncViewInfo()
{
    if (m_editor)
        m_editor->view = viewInfo();
}

void CanvasView::updateRulers()
{
    if (m_hRuler)
        m_hRuler->update();
    if (m_vRuler)
        m_vRuler->update();
}

void CanvasView::applyRulersVisibility()
{
    const bool show = m_editor && m_editor->state.showRulers;
    setViewportMargins(show ? 22 : 0, show ? 22 : 0, 0, 0);
    m_hRuler->setVisible(show);
    m_vRuler->setVisible(show);
    m_rulerCorner->setVisible(show);
    updateScrollBars();
}

void CanvasView::updateScrollBars()
{
    if (!m_editor || m_editor->document.image.isNull()) {
        horizontalScrollBar()->setRange(0, 0);
        verticalScrollBar()->setRange(0, 0);
        return;
    }
    const QSize content(int(std::ceil(m_editor->document.width() * m_zoom)) + 2 * kMargin,
                        int(std::ceil(m_editor->document.height() * m_zoom)) + 2 * kMargin);
    const QSize viewportSize = viewport()->size();
    horizontalScrollBar()->setRange(0, std::max(0, content.width() - viewportSize.width()));
    verticalScrollBar()->setRange(0, std::max(0, content.height() - viewportSize.height()));
    horizontalScrollBar()->setPageStep(viewportSize.width());
    verticalScrollBar()->setPageStep(viewportSize.height());
    horizontalScrollBar()->setSingleStep(20);
    verticalScrollBar()->setSingleStep(20);
}

void CanvasView::centerOnImagePoint(const QPointF &imagePos)
{
    const QPointF widget = imageToWidget(imagePos);
    horizontalScrollBar()->setValue(horizontalScrollBar()->value()
                                    + int(widget.x() - viewport()->width() / 2.0));
    verticalScrollBar()->setValue(verticalScrollBar()->value()
                                  + int(widget.y() - viewport()->height() / 2.0));
    viewport()->update();
    syncViewInfo();
    emit viewChanged();
}

void CanvasView::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    updateScrollBars();
    const int left = viewport()->x();
    const int top = viewport()->y();
    if (m_rulerCorner)
        m_rulerCorner->setGeometry(0, 0, left, top);
    if (m_hRuler)
        m_hRuler->setGeometry(left, 0, viewport()->width(), top);
    if (m_vRuler)
        m_vRuler->setGeometry(0, top, left, viewport()->height());
    updateRulers();
}

void CanvasView::paintEvent(QPaintEvent *)
{
    syncViewInfo();
    QPainter painter(viewport());
    const UiPalette ui = m_editor ? uiPalette(m_editor->state.themeMode) : uiPalette(ThemeMode::Light);
    painter.fillRect(viewport()->rect(), ui.workspace);

    if (!m_editor || m_editor->document.image.isNull())
        return;

    const ViewTransform t = viewTransform();
    const QRectF target = t.imageRectToWidget(QRectF(m_editor->document.rect()));

    // Shadow.
    QColor shadow = ui.shadow;
    shadow.setAlphaF(ui.shadowAlpha);
    painter.setPen(Qt::NoPen);
    painter.setBrush(shadow);
    painter.drawRect(target.translated(3, 3));

    painter.setRenderHint(QPainter::SmoothPixmapTransform, m_zoom < 1.0);
    painter.drawImage(target, m_editor->document.image);

    if (m_editor->selection.active)
        selDraw(*m_editor, painter);

    if (m_editor->state.showGrid)
        drawGrid(painter);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    m_editor->tools().drawOverlay(painter, t);
    painter.restore();

    drawResizeHandles(painter);
}

void CanvasView::drawGrid(QPainter &painter)
{
    static const int steps[] = { 1, 2, 5, 10, 20, 40 };
    int step = steps[0];
    for (int s : steps) {
        if (s * m_zoom >= 5) {
            step = s;
            break;
        }
        step = s;
    }
    const ViewTransform t = viewTransform();
    const QRectF r = t.imageRectToWidget(QRectF(m_editor->document.rect()));
    const qreal dpr = devicePixelRatioF();
    auto snap = [dpr](double v) { return std::round(v * dpr) / dpr + 0.5 / dpr; };
    QPen pen;
    pen.setStyle(Qt::CustomDashLine);
    pen.setDashPattern({ 1, 1 });
    pen.setWidth(1);
    for (int x = step; x < m_editor->document.width(); x += step) {
        pen.setColor(QColor(x % (step * 4) == 0 ? kGridColors[1] : kGridColors[0]));
        painter.setPen(pen);
        const double wx = snap(t.imageToWidget(QPointF(x, 0)).x());
        painter.drawLine(QPointF(wx, r.top()), QPointF(wx, r.bottom()));
    }
    for (int y = step; y < m_editor->document.height(); y += step) {
        pen.setColor(QColor(y % (step * 4) == 0 ? kGridColors[1] : kGridColors[0]));
        painter.setPen(pen);
        const double wy = snap(t.imageToWidget(QPointF(0, y)).y());
        painter.drawLine(QPointF(r.left(), wy), QPointF(r.right(), wy));
    }
}

PointerEvent CanvasView::pointerEvent(QMouseEvent *event, int clickCount) const
{
    PointerEvent e;
    e.imagePos = widgetToImage(event->position());
    Qt::MouseButtons buttons = event->buttons();
    if (event->button() != Qt::NoButton)
        buttons |= event->button();
    if (buttons & Qt::RightButton)
        e.button = Button::Right;
    else if (buttons & Qt::MiddleButton)
        e.button = Button::Right;  // deliberate legacy quirk
    else if (buttons & Qt::LeftButton)
        e.button = Button::Left;
    else
        e.button = Button::None;
    if (event->modifiers() & Qt::ShiftModifier)
        e.mods |= Mod::Shift;
    if (event->modifiers() & Qt::ControlModifier)
        e.mods |= Mod::Control;
    if (event->modifiers() & Qt::AltModifier)
        e.mods |= Mod::Alt;
    e.clickCount = clickCount;
    return e;
}

KeyEvent CanvasView::keyEvent(QKeyEvent *event) const
{
    KeyEvent e;
    e.mods = Mods();
    if (event->modifiers() & Qt::ShiftModifier)
        e.mods |= Mod::Shift;
    if (event->modifiers() & Qt::ControlModifier)
        e.mods |= Mod::Control;
    if (event->modifiers() & Qt::AltModifier)
        e.mods |= Mod::Alt;
    e.text = event->text();

    switch (event->key()) {
    case Qt::Key_Left: e.key = Key::Left; break;
    case Qt::Key_Right: e.key = Key::Right; break;
    case Qt::Key_Up: e.key = Key::Up; break;
    case Qt::Key_Down: e.key = Key::Down; break;
    case Qt::Key_Home: e.key = Key::Home; break;
    case Qt::Key_End: e.key = Key::End; break;
    case Qt::Key_PageUp: e.key = Key::PageUp; break;
    case Qt::Key_PageDown: e.key = Key::PageDown; break;
    case Qt::Key_Backspace: e.key = Key::Backspace; break;
    case Qt::Key_Delete: e.key = Key::Delete; break;
    case Qt::Key_Return:
    case Qt::Key_Enter: e.key = Key::Return; break;
    case Qt::Key_Escape: e.key = Key::Escape; break;
    case Qt::Key_Tab: e.key = Key::Tab; break;
    case Qt::Key_Plus: e.key = Key::Plus; break;
    case Qt::Key_Minus: e.key = Key::Minus; break;
    case Qt::Key_Equal: e.key = Key::Equal; break;
    case Qt::Key_F1: e.key = Key::F1; break;
    case Qt::Key_F4: e.key = Key::F4; break;
    case Qt::Key_F11: e.key = Key::F11; break;
    case Qt::Key_F12: e.key = Key::F12; break;
    default:
        if (event->key() >= Qt::Key_A && event->key() <= Qt::Key_Z)
            e.key = Key(int(Key::A) + (event->key() - Qt::Key_A));
        break;
    }
    return e;
}

void CanvasView::mousePressEvent(QMouseEvent *event)
{
    if (!m_editor)
        return;
    syncViewInfo();
    setFocus();
    updateMouse(event->position().toPoint());

    if (event->button() == Qt::LeftButton && !m_toolDragging) {
        const int handle = resizeHandleHit(event->position());
        if (handle) {
            m_editor->toolCommitPending();
            m_dragHandle = handle;
            m_newWidth = m_editor->document.width();
            m_newHeight = m_editor->document.height();
            viewport()->update();
            return;
        }
    }

    if (m_toolDragging && event->button() != Qt::NoButton
        && (event->button() == Qt::RightButton ? Button::Right : Button::Left) != m_toolButton) {
        m_editor->toolCancel();
        m_toolDragging = false;
        return;
    }

    m_toolDragging = true;
    m_toolButton = pointerEvent(event, 1).button;
    m_editor->toolPress(pointerEvent(event, 1));
}

void CanvasView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (!m_editor)
        return;
    updateMouse(event->position().toPoint());
    // GTK delivered press, press, 2BUTTON. Replay both presses here and keep
    // the drag state so the release that follows reaches the tool.
    m_toolDragging = true;
    m_toolButton = pointerEvent(event, 1).button;
    m_editor->toolPress(pointerEvent(event, 1));
    m_editor->toolPress(pointerEvent(event, 2));
}

void CanvasView::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_editor)
        return;
    syncViewInfo();
    updateMouse(event->position().toPoint());

    if (m_dragHandle) {
        const QPointF image = widgetToImage(event->position());
        if (m_dragHandle & 1)
            m_newWidth = std::clamp(int(std::lround(image.x())), 1, MaxImageDim);
        if (m_dragHandle & 2)
            m_newHeight = std::clamp(int(std::lround(image.y())), 1, MaxImageDim);
        m_editor->notifyStatus();
        viewport()->update();
        return;
    }

    PointerEvent e = pointerEvent(event, 1);
    if (event->buttons() == Qt::NoButton)
        e.button = Button::None;
    m_editor->toolMotion(e);
}

void CanvasView::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_editor)
        return;
    if (m_dragHandle) {
        const int w = m_newWidth;
        const int h = m_newHeight;
        m_dragHandle = 0;
        m_editor->setSize(w, h);
        viewport()->update();
        return;
    }
    if (!m_toolDragging)
        return;
    m_toolDragging = false;
    m_editor->toolRelease(pointerEvent(event, 1));
}

void CanvasView::leaveEvent(QEvent *event)
{
    m_mouseImage = QPoint(-1, -1);
    if (m_editor)
        m_editor->notifyStatus();
    emit mouseMoved(m_mouseImage);
    updateRulers();
    QAbstractScrollArea::leaveEvent(event);
}

void CanvasView::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        m_wheelAccum += event->angleDelta().y();
        while (m_wheelAccum >= 120) {
            zoomStep(1);
            m_wheelAccum -= 120;
        }
        while (m_wheelAccum <= -120) {
            zoomStep(-1);
            m_wheelAccum += 120;
        }
        event->accept();
        return;
    }
    QAbstractScrollArea::wheelEvent(event);
}

void CanvasView::keyPressEvent(QKeyEvent *event)
{
    if (!m_editor) {
        QAbstractScrollArea::keyPressEvent(event);
        return;
    }
    syncViewInfo();
    if (m_editor->toolKey(keyEvent(event)))
        return;
    QAbstractScrollArea::keyPressEvent(event);
}

void CanvasView::contextMenuEvent(QContextMenuEvent *event)
{
    if (!m_editor)
        return;
    m_editor->contextMenuRequested(QRectF(widgetToImage(event->pos()), QSizeF(1, 1)).topLeft());
}

void CanvasView::inputMethodEvent(QInputMethodEvent *event)
{
    if (!m_editor) {
        QAbstractScrollArea::inputMethodEvent(event);
        return;
    }
    m_editor->toolInputMethod(event->commitString(), event->preeditString());
    event->accept();
}

QVariant CanvasView::inputMethodQuery(Qt::InputMethodQuery query) const
{
    if (query == Qt::ImCursorRectangle && m_editor) {
        const QPointF p = imageToWidget(QPointF(m_mouseImage));
        return QRectF(p, QSizeF(2, 18)).toRect();
    }
    return QAbstractScrollArea::inputMethodQuery(query);
}

int CanvasView::resizeHandleHit(const QPointF &widgetPos) const
{
    if (!m_editor || m_editor->document.image.isNull())
        return 0;
    const ViewTransform t = viewTransform();
    const double iw = m_editor->document.width() * t.zoom;
    const double ih = m_editor->document.height() * t.zoom;
    const double right = t.origin.x() + iw + 2;
    const double bottom = t.origin.y() + ih + 2;
    const double radius = 7.0;
    if (qAbs(widgetPos.x() - right) <= radius && qAbs(widgetPos.y() - bottom) <= radius)
        return 3;
    if (qAbs(widgetPos.x() - right) <= radius && qAbs(widgetPos.y() - (t.origin.y() + ih / 2)) <= radius)
        return 1;
    if (qAbs(widgetPos.x() - (t.origin.x() + iw / 2)) <= radius && qAbs(widgetPos.y() - bottom) <= radius)
        return 2;
    return 0;
}

void CanvasView::drawResizeHandles(QPainter &painter)
{
    if (!m_editor || m_editor->document.image.isNull())
        return;
    const ViewTransform t = viewTransform();
    const double iw = m_editor->document.width() * t.zoom;
    const double ih = m_editor->document.height() * t.zoom;

    if (m_dragHandle) {
        QPen pen(palette().color(QPalette::WindowText), 1, Qt::DashLine);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(t.origin.x() - 0.5, t.origin.y() - 0.5,
                                m_newWidth * t.zoom + 1, m_newHeight * t.zoom + 1));
        return;
    }

    painter.setPen(QPen(QColor(0x40, 0x40, 0x40), 1));
    painter.setBrush(QColor(0xF0, 0xF0, 0xF0));
    const double size = 5;
    auto handle = [&](double x, double y) {
        painter.drawRect(QRectF(x - size / 2, y - size / 2, size, size));
    };
    handle(t.origin.x() + iw + 2, t.origin.y() + ih / 2);
    handle(t.origin.x() + iw / 2, t.origin.y() + ih + 2);
    handle(t.origin.x() + iw + 2, t.origin.y() + ih + 2);
}

void CanvasView::updateMouse(QPoint widgetPos)
{
    const QPointF image = widgetToImage(widgetPos);
    m_mouseImage = QPoint(int(std::floor(image.x())), int(std::floor(image.y())));
    if (m_editor && (m_mouseImage.x() < 0 || m_mouseImage.y() < 0
                     || m_mouseImage.x() >= m_editor->document.width()
                     || m_mouseImage.y() >= m_editor->document.height())) {
        m_mouseImage = QPoint(-1, -1);
    }
    if (m_editor)
        m_editor->notifyStatus();
    emit mouseMoved(m_mouseImage);
    updateRulers();
    updateCursor();
}

void CanvasView::updateCursor()
{
    if (!m_editor)
        return;
    const int handle = m_dragHandle ? m_dragHandle : resizeHandleHit(viewport()->mapFromGlobal(QCursor::pos()));
    if (handle == 1) {
        viewport()->setCursor(Qt::SizeHorCursor);
        return;
    }
    if (handle == 2) {
        viewport()->setCursor(Qt::SizeVerCursor);
        return;
    }
    if (handle == 3) {
        viewport()->setCursor(Qt::SizeFDiagCursor);
        return;
    }
    const CursorKind kind = m_editor->tools().cursorAt(QPointF(m_mouseImage));
    viewport()->setCursor(cursorFor(kind));
}

} // namespace lp
