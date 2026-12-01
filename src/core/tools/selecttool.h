// Rectangular and free-form selection tools (CSelectTool /
// CFreehandSelectTool). They edit the editor's Selection directly and reuse
// the operations in selection.h for lift, commit and clear.
#pragma once

#include "input.h"
#include "tool.h"

#include <QPointF>
#include <QRectF>
#include <QVector>

namespace lp {

class SelectTool : public Tool {
public:
    enum class Kind { Rect, Free };

    explicit SelectTool(Kind kind = Kind::Rect) : m_kind(kind) {}

    void setKind(Kind kind) { m_kind = kind; }
    Kind kind() const { return m_kind; }

    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    bool key(const KeyEvent &e) override;
    void cancel() override;
    void commitPending() override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;
    bool transformLive(SelOp op) override;

private:
    enum class Mode { None, Create, Free, Move, Size };

    void finishFree();
    double zoom() const;

    Kind m_kind = Kind::Rect;
    Mode m_mode = Mode::None;
    double m_x0 = 0, m_y0 = 0, m_x1 = 0, m_y1 = 0;
    QVector<QPointF> m_free;
    int m_handle = -1;
    QRectF m_r0;
    double m_px = 0, m_py = 0;
    bool m_smear = false;
};

} // namespace lp
