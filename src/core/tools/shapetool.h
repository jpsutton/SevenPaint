// Shape tool: draws the selected template shape, then lets the user reshape,
// rotate, flip and recolour it before it is committed (CShapeTool states
// Init -> Creating -> Modifying).
#pragma once

#include "tool.h"

#include <QImage>
#include <QPainterPath>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QVector>

namespace lp {

class ShapeTool : public Tool {
public:
    ShapeTool() = default;

    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    bool key(const KeyEvent &e) override;
    void cancel() override;
    void commitPending() override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;
    bool transformLive(SelOp op) override;

    // Re-render with the current size, colours and media (legacy shape_refresh).
    void refresh();

    bool isActive() const { return m_active; }
    bool isCreating() const { return m_creating; }

private:
    static constexpr int MaxPoints = 4096;

    bool isPointShape() const;
    double zoom() const;
    int shapeSize() const;
    QRectF shapeBBox() const;
    QPainterPath imagePath() const;
    void render();
    void commit();
    void cancelShape();
    bool shapeTransform(SelOp op);
    void setBBox(const QRectF &r0, const QRectF &r);
    int hitTracker(const QRectF &r, QPointF p) const;

    bool m_active = false;
    bool m_creating = false;
    bool m_closedPoly = false;
    bool m_swap = false;      // started with the right button: colours swap
    bool m_down = false;
    ShapeKind m_kind = ShapeKind::Line;
    double m_x0 = 0, m_y0 = 0, m_x1 = 0, m_y1 = 0;   // template rect, unnormalised
    int m_rot = 0;                                  // quarter turns
    QVector<QPointF> m_pts;                          // line / curve / polygon
    QVector<QPointF> m_pts0;                         // before a handle drag
    int m_curveStage = 0;                            // 0 creating, 1 bend 1, 2 bend 2
    int m_handle = -1;                              // 0..8 tracker, 10/11 line ends
    QRectF m_r0;
    QPointF m_dragStart;
    QImage m_base;                                  // image before the live shape
    QRect m_lastDirty;                              // last region painted from m_base
};

} // namespace lp
