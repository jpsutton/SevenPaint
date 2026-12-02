// Eraser tool (CEraserTool): left button paints colour 2, right button
// replaces colour 1 with colour 2 only.
#pragma once

#include "tool.h"

#include <QPoint>
#include <QPointF>

#include <memory>

namespace lp {

class EraserTool : public Tool {
public:
    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    bool key(const KeyEvent &e) override;
    void cancel() override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    int nibSize() const;
    void plot(const QPoint &from, const QPoint &to);

    QPoint m_last;
    QPointF m_hover { -1, -1 };
    Button m_button = Button::Left;
    bool m_down = false;
};

std::unique_ptr<Tool> makeEraserTool();

} // namespace lp
