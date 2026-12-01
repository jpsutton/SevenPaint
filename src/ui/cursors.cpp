#include "cursors.h"
#include "icons.h"

#include <QGuiApplication>
#include <QHash>
#include <QScreen>

namespace lp {

namespace {

constexpr int kCursorSize = 24;   // legacy draw_icon_mode(cr, icon, 24, false)

struct CursorSpec {
    const char *icon = nullptr;
    int hotX = -1;
    int hotY = -1;
};

CursorSpec specFor(CursorKind kind)
{
    switch (kind) {
    case CursorKind::Pencil:
        return { "cur-pencil", 2, 21 };
    case CursorKind::Fill:
        return { "cur-fill", 3, 19 };
    case CursorKind::Picker:
        return { "cur-picker", 2, 21 };
    case CursorKind::Zoom:
        return { "cur-zoom", 9, 9 };
    default:
        return {};
    }
}

qreal screenDpr()
{
    if (const QScreen *screen = QGuiApplication::primaryScreen())
        return screen->devicePixelRatio();
    return 1.0;
}

} // namespace

QPoint cursorHotspot(CursorKind kind)
{
    const CursorSpec spec = specFor(kind);
    return spec.icon ? QPoint(spec.hotX, spec.hotY) : QPoint(-1, -1);
}

QPixmap cursorPixmap(CursorKind kind, qreal dpr)
{
    const CursorSpec spec = specFor(kind);
    if (!spec.icon)
        return {};
    if (dpr <= 0)
        dpr = screenDpr();
    // Cursors sit on the canvas, so they are always drawn in light mode.
    return iconPixmap(QString::fromLatin1(spec.icon), kCursorSize, false, dpr);
}

QCursor cursorFor(CursorKind kind)
{
    const CursorSpec spec = specFor(kind);
    if (spec.icon) {
        const qreal dpr = screenDpr();
        static QHash<QString, QCursor> cache;
        const QString key = QStringLiteral("%1|%2").arg(int(kind)).arg(dpr, 0, 'g', 4);
        const auto it = cache.constFind(key);
        if (it != cache.constEnd())
            return it.value();
        const QCursor cursor(cursorPixmap(kind, dpr), spec.hotX, spec.hotY);
        cache.insert(key, cursor);
        return cursor;
    }

    switch (kind) {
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
