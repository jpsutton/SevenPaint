// Fill tool (CFloodTool): ExtFloodFill(FLOODFILLSURFACE), an exact 32-bit
// colour match, 4-connected scanline fill.
#pragma once

#include "tool.h"

#include <memory>

namespace lp {

class FillTool : public Tool {
public:
    void press(const PointerEvent &e) override;
    CursorKind cursorAt(QPointF imagePos) override;
};

std::unique_ptr<Tool> makeFillTool();

} // namespace lp
