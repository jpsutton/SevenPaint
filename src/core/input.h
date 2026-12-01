// Tool input contracts. Deliberately free of Qt event types so core can be
// driven from tests without a widget or a window system.
#pragma once

#include <QFlags>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QString>

namespace lp {

enum class Button { None, Left, Right, Middle };

enum class Mod {
    None = 0,
    Shift = 0x1,
    Control = 0x2,
    Alt = 0x4,
    Meta = 0x8
};
Q_DECLARE_FLAGS(Mods, Mod)

enum class Key {
    None,
    Left, Right, Up, Down,
    Home, End, PageUp, PageDown,
    Backspace, Delete, Return, Escape, Tab,
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Plus, Minus, Equal,
    F1, F4, F11, F12
};

struct PointerEvent {
    QPointF imagePos;
    Button button = Button::Left;
    Mods mods;
    int clickCount = 1;   // 1 = press, 2 = double-click press
};

struct KeyEvent {
    Key key = Key::None;
    Mods mods;
    QString text;        // committed text, if any
};

// Image <-> widget mapping. CanvasView owns the real value; tools read it.
struct ViewTransform {
    double zoom = 1.0;
    QPointF origin;      // widget position of image pixel (0, 0)

    QPointF imageToWidget(const QPointF &p) const { return origin + p * zoom; }
    QPointF widgetToImage(const QPointF &p) const { return (p - origin) / zoom; }
    QRectF imageRectToWidget(const QRectF &r) const
    {
        return QRectF(imageToWidget(r.topLeft()), r.size() * zoom);
    }
    double widgetLength(double imageLength) const { return imageLength * zoom; }
    double imageLength(double widgetLength) const { return widgetLength / zoom; }
};

struct ViewInfo {
    ViewTransform transform;
    QRectF visibleImageRect;
    QSize viewportSize;
};

} // namespace lp

Q_DECLARE_OPERATORS_FOR_FLAGS(lp::Mods)
