// Colour picker (CPickColorTool). On release it sets colour 1 (left button)
// or colour 2 (right button) and returns to the previous tool.
#pragma once

#include "tool.h"

#include <QPointF>

#include <memory>

namespace lp {

class PickerTool : public Tool {
public:
    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    Rgb pickAt(const QPointF &pos) const;

    QPointF m_hover { -1, -1 };
    Rgb m_picked { 0, 0, 0 };
    Button m_button = Button::Left;
    bool m_active = false;
};

std::unique_ptr<Tool> makePickerTool();

} // namespace lp
