// Pencil tool (CPencilTool): freehand Bresenham line with a square nib,
// written straight into the canvas.
#pragma once

#include "tool.h"

#include <QPoint>

#include <memory>

namespace lp {

class PencilTool : public Tool {
public:
    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    bool key(const KeyEvent &e) override;
    void cancel() override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    int nibSize() const;
    QRgb strokeColor() const;
    void plot(const QPoint &from, const QPoint &to);

    QPoint m_last;
    Button m_button = Button::Left;
    bool m_down = false;
};

std::unique_ptr<Tool> makePencilTool();

} // namespace lp
