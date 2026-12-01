// Scrollable canvas: image rendering, rulers, input mapping and zoom.
#pragma once

#include "input.h"

#include <QAbstractScrollArea>
#include <QPoint>

class QPainter;

namespace lp {

class Editor;
class RulerWidget;

class CanvasView : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit CanvasView(Editor *editor, QWidget *parent = nullptr);

    Editor *editor() const { return m_editor; }
    void setEditor(Editor *editor);

    double zoom() const { return m_zoom; }
    void setZoom(double zoom, QPointF anchorWidget = QPointF(-1, -1));
    void zoomStep(int direction);

    ViewTransform viewTransform() const;
    ViewInfo viewInfo() const;
    QPointF widgetToImage(const QPointF &p) const;
    QPointF imageToWidget(const QPointF &p) const;
    QPoint mouseImagePos() const { return m_mouseImage; }

    void updateView();
    void centerOnImagePoint(const QPointF &imagePos);
    void syncViewInfo();

signals:
    void zoomChanged(double zoom);
    void viewChanged();
    void mouseMoved(QPoint imagePos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

private:
    void updateScrollBars();
    void updateRulers();
    void applyRulersVisibility();
    int resizeHandleHit(const QPointF &widgetPos) const;
    void drawResizeHandles(QPainter &painter);
    PointerEvent pointerEvent(QMouseEvent *event, int clickCount) const;
    KeyEvent keyEvent(QKeyEvent *event) const;
    void updateMouse(QPoint widgetPos);
    void updateCursor();
    void drawGrid(QPainter &painter);

    Editor *m_editor = nullptr;
    double m_zoom = 1.0;
    QPoint m_mouseImage { -1, -1 };
    int m_wheelAccum = 0;
    bool m_spacePanning = false;

    RulerWidget *m_hRuler = nullptr;
    RulerWidget *m_vRuler = nullptr;
    QWidget *m_rulerCorner = nullptr;

    int m_dragHandle = 0;   // 0 none, 1 right, 2 bottom, 3 corner
    int m_newWidth = 0;
    int m_newHeight = 0;
    bool m_toolDragging = false;
    Button m_toolButton = Button::Left;
};

} // namespace lp
