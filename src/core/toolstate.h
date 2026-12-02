// Mutable tool and view state (the non-widget half of the legacy App).
#pragma once

#include "input.h"
#include "types.h"

#include <QString>

namespace lp {

struct ToolState {
    ToolId tool = ToolId::Pencil;
    ToolId previousTool = ToolId::Pencil;

    BrushKind brushKind = BrushKind::Regular;
    ShapeKind shapeKind = ShapeKind::Line;
    MediaKind outline = MediaKind::Solid;
    MediaKind fill = MediaKind::None;

    int sizePx[toolCount] = {};
    int brushSizePx[brushCount] = {};

    Rgb color1 { 0, 0, 0 };
    Rgb color2 { 1, 1, 1 };
    int activeColor = 1;  // 1 or 2

    Rgb custom[NCustomColors] = {};
    int customCount = 0;

    bool transparentSelection = false;
    bool antialias = true;

    // Text attributes.
    QString fontFamily = QStringLiteral("Carlito");
    int fontSize = 11;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strike = false;
    bool textOpaque = false;

    // View state.
    double zoom = 1.0;
    bool showRulers = false;
    bool showGrid = false;
    bool customTitleBar = true;
    bool showStatus = true;
    ThemeMode themeMode = ThemeMode::Auto;
    int bmpWidth = 0;   // last window/canvas size (0 = unset)
    int bmpHeight = 0;
};

} // namespace lp
