// CursorKind -> QCursor mapping, including the custom drawn hotspots.
#pragma once

#include "core/types.h"

#include <QCursor>
#include <QPixmap>

namespace lp {

// Legacy hotspot in the 24x24 cursor pixmap; (-1,-1) for stock cursors.
QPoint cursorHotspot(CursorKind kind);

// Cursor artwork at `dpr` (0 = the primary screen's device pixel ratio).
QPixmap cursorPixmap(CursorKind kind, qreal dpr = 0.0);

QCursor cursorFor(CursorKind kind);

} // namespace lp
