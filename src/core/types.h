// Core value types shared by every sevenpaint module.
#pragma once

#include <QColor>
#include <QRgb>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lp {

// Limits recovered from mspaint.exe 6.1.
inline constexpr int MaxImageDim = 0xFFFF;   // CImageAttr::OnOK upper bound
inline constexpr int UndoLevels = 50;        // CUndoBmObj ring size
inline constexpr int NCustomColors = 10;

// Tools (CImgTool / CPaintTool subclasses).
enum class ToolId {
    SelectRect, SelectFree,
    Pencil, Fill, Text, Eraser, Picker, Zoom,
    Brush,  // uses ToolState::brushKind
    Shape,  // uses ToolState::shapeKind
    Count
};
inline constexpr int toolCount = static_cast<int>(ToolId::Count);

// Brushes gallery order (CPaintToolManager::OnChange*Thickness).
enum class BrushKind {
    Regular, Calligraphy1, Calligraphy2, Airbrush, Oil,
    Crayon, Marker, NaturalPencil, Watercolor,
    Count
};
inline constexpr int brushCount = static_cast<int>(BrushKind::Count);

// Shapes gallery order (CShapeStore::CreateShapes).
enum class ShapeKind {
    Line, Curve, Oval, Rect, RoundRect,
    Polygon, Triangle, RightTriangle, Diamond,
    Pentagon, Hexagon, RightArrow, LeftArrow, UpArrow,
    DownArrow, Star4, Star5, Star6, RoundRectCallout,
    OvalCallout, CloudCallout, Heart, Lightning,
    Count
};
inline constexpr int shapeCount = static_cast<int>(ShapeKind::Count);

// Outline / fill media (CShapeModesGallery).
enum class MediaKind {
    None, Solid, Crayon, Marker, Oil, NaturalPencil, Watercolor,
    Count
};
inline constexpr int mediaCount = static_cast<int>(MediaKind::Count);

enum class ThemeMode { Auto, Light, Dark };

enum class CursorKind {
    Pencil, Fill, Picker, Zoom, Cross, IBeam, Move,
    ResizeNS, ResizeEW, ResizeNWSE, ResizeNESW, Arrow
};

// Selection transform operations (legacy SEL_OP_*).
enum class SelOp { RotateRight, RotateLeft, Rotate180, FlipH, FlipV, Invert };

// Legacy code stores colours as doubles in 0..1. Keep that representation so
// the recovered pixel code ports without rounding changes.
struct Rgb {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;

    Rgb() = default;
    Rgb(double rr, double gg, double bb) : r(rr), g(gg), b(bb) {}

    static Rgb fromQColor(const QColor &c)
    {
        return { c.redF(), c.greenF(), c.blueF() };
    }
    static Rgb fromRgb(QRgb p)
    {
        return { qRed(p) / 255.0, qGreen(p) / 255.0, qBlue(p) / 255.0 };
    }

    QColor toQColor() const
    {
        return QColor::fromRgbF(clamp(r), clamp(g), clamp(b));
    }
    QRgb toRgb() const
    {
        return qRgb(byte(r), byte(g), byte(b));
    }

private:
    static double clamp(double v) { return std::clamp(v, 0.0, 1.0); }
    static int byte(double v) { return static_cast<int>(std::lround(clamp(v) * 255.0)); }
};

inline bool operator==(const Rgb &a, const Rgb &b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b;
}
inline bool operator!=(const Rgb &a, const Rgb &b) { return !(a == b); }

} // namespace lp
