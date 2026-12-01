// CursorKind -> QCursor mapping, including the custom drawn hotspots.
#pragma once

#include "core/types.h"

#include <QCursor>

namespace lp {

QCursor cursorFor(CursorKind kind);

} // namespace lp
