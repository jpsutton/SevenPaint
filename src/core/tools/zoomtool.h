// Magnifier (CZoomTool): steps through the zoom presets and previews the area
// the next zoom level will show with a difference-blended rectangle.
#pragma once

#include "tool.h"

#include <QPointF>

#include <memory>

namespace lp {

class ZoomTool : public Tool {
public:
    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    QPointF m_hover { -1, -1 };
};

std::unique_ptr<Tool> makeZoomTool();

} // namespace lp
