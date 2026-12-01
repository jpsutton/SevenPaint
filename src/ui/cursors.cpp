#include "cursors.h"

namespace lp {

QCursor cursorFor(CursorKind kind)
{
    switch (kind) {
    case CursorKind::Pencil:
    case CursorKind::Fill:
    case CursorKind::Picker:
    case CursorKind::Zoom:
        return QCursor(Qt::CrossCursor);
    case CursorKind::IBeam:
        return QCursor(Qt::IBeamCursor);
    case CursorKind::Move:
        return QCursor(Qt::SizeAllCursor);
    case CursorKind::ResizeNS:
        return QCursor(Qt::SizeVerCursor);
    case CursorKind::ResizeEW:
        return QCursor(Qt::SizeHorCursor);
    case CursorKind::ResizeNWSE:
        return QCursor(Qt::SizeFDiagCursor);
    case CursorKind::ResizeNESW:
        return QCursor(Qt::SizeBDiagCursor);
    case CursorKind::Cross:
        return QCursor(Qt::CrossCursor);
    case CursorKind::Arrow:
    default:
        return QCursor(Qt::ArrowCursor);
    }
}

} // namespace lp
