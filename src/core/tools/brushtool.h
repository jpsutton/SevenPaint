// Brush tool: freehand artistic media plus the airbrush scatter timer.
#pragma once

#include "brush/airbrush.h"
#include "tool.h"

#include <QImage>
#include <QPointF>
#include <QTimer>

#include <memory>

namespace lp {

class BrushTool : public Tool {
public:
    BrushTool();
    ~BrushTool() override;

    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    void cancel() override;
    void commitPending() override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    BrushKind kind() const;
    int strokeSize() const;
    Rgb strokeColor() const;
    void tickAirbrush();

    QTimer m_airTimer;
    AirbrushState m_air;
    QImage m_base;
    BrushKind m_kind = BrushKind::Regular;
    Rgb m_color;
    QPointF m_hover;
    Button m_button = Button::Left;
    bool m_down = false;
};

std::unique_ptr<Tool> makeBrushTool();

} // namespace lp
