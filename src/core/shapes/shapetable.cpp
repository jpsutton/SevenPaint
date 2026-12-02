#include "shapetable.h"

#include "shapepath.h"

#include <array>

namespace lp {
namespace {

constexpr Prim line(double x0, double y0, double x1, double y1)
{
    return Prim { PrimType::Line, { x0, y0, x1, y1, 0, 0, 0, 0 } };
}

constexpr Prim bezier(double x0, double y0, double c1x, double c1y,
                      double c2x, double c2y, double x1, double y1)
{
    return Prim { PrimType::Bezier, { x0, y0, c1x, c1y, c2x, c2y, x1, y1 } };
}

constexpr Prim arc(double l, double t, double r, double b, double startDeg, double sweepDeg)
{
    return Prim { PrimType::Arc, { l, t, r, b, startDeg, sweepDeg, 0, 0 } };
}

constexpr Prim ellipse(double l, double t, double r, double b)
{
    return Prim { PrimType::Ellipse, { l, t, r, b, 0, 0, 0, 0 } };
}

constexpr Prim roundRect(double l, double t, double r, double b)
{
    return Prim { PrimType::RoundRect, { l, t, r, b, 0, 0, 0, 0 } };
}

template <int N>
constexpr ShapeTemplate tmpl(const Prim (&prims)[N])
{
    return ShapeTemplate { prims, N };
}

// ---- template shapes, all in the -50..50 box -----------------------------
// Captured from CShapeStore::Create* in mspaint.exe 6.1.

constexpr Prim p_rect[] = {
    line(-50, -50, 50, -50), line(50, -50, 50, 50),
    line(50, 50, -50, 50), line(-50, 50, -50, -50),
};
constexpr Prim p_oval[] = { ellipse(-50, -50, 50, 50) };
constexpr Prim p_rrect[] = { roundRect(-50, -50, 50, 50) };
constexpr Prim p_tri[] = {
    line(0, -50, 50, 50), line(50, 50, -50, 50), line(-50, 50, 0, -50),
};
constexpr Prim p_rtri[] = {
    line(-50, -50, 50, 50), line(50, 50, -50, 50), line(-50, 50, -50, -50),
};
constexpr Prim p_diamond[] = {
    line(0, -50, 50, 0), line(50, 0, 0, 50),
    line(0, 50, -50, 0), line(-50, 0, 0, -50),
};
constexpr Prim p_pent[] = {
    line(0, -50, -50, -12), line(-50, -12, -31, 50), line(-31, 50, 31, 50),
    line(31, 50, 50, -12), line(50, -12, 0, -50),
};
constexpr Prim p_hex[] = {
    line(0, -50, -50, -25), line(-50, -25, -50, 25), line(-50, 25, 0, 50),
    line(0, 50, 50, 25), line(50, 25, 50, -25), line(50, -25, 0, -50),
};
constexpr Prim p_rarrow[] = {
    line(0, -50, 0, -25), line(0, -25, -50, -25), line(-50, -25, -50, 25),
    line(-50, 25, 0, 25), line(0, 25, 0, 50), line(0, 50, 50, 0),
    line(50, 0, 0, -50),
};
constexpr Prim p_larrow[] = {
    line(-50, 0, 0, 50), line(0, 50, 0, 25), line(0, 25, 50, 25),
    line(50, 25, 50, -25), line(50, -25, 0, -25), line(0, -25, 0, -50),
    line(0, -50, -50, 0),
};
constexpr Prim p_uarrow[] = {
    line(0, -50, -50, 0), line(-50, 0, -25, 0), line(-25, 0, -25, 50),
    line(-25, 50, 25, 50), line(25, 50, 25, 0), line(25, 0, 50, 0),
    line(50, 0, 0, -50),
};
constexpr Prim p_darrow[] = {
    line(-50, 0, 0, 50), line(0, 50, 50, 0), line(50, 0, 25, 0),
    line(25, 0, 25, -50), line(25, -50, -25, -50), line(-25, -50, -25, 0),
    line(-25, 0, -50, 0),
};
constexpr Prim p_star4[] = {
    line(-50, 0, -12, -12), line(-12, -12, 0, -50), line(0, -50, 12, -12),
    line(12, -12, 50, 0), line(50, 0, 12, 12), line(12, 12, 0, 50),
    line(0, 50, -12, 12), line(-12, 12, -50, 0),
};
constexpr Prim p_star5[] = {
    line(0, -50, -12, -12), line(-12, -12, -50, -11), line(-50, -11, -20, 12),
    line(-20, 12, -31, 50), line(-31, 50, 0, 28), line(0, 28, 31, 50),
    line(31, 50, 20, 12), line(20, 12, 50, -11), line(50, -11, 12, -12),
    line(12, -12, 0, -50),
};
constexpr Prim p_star6[] = {
    line(0, -50, 18, -25), line(18, -25, 50, -25), line(50, -25, 34, 0),
    line(34, 0, 50, 25), line(50, 25, 18, 25), line(18, 25, 0, 50),
    line(0, 50, -18, 25), line(-18, 25, -50, 25), line(-50, 25, -34, 0),
    line(-34, 0, -50, -25), line(-50, -25, -18, -25), line(-18, -25, 0, -50),
};
constexpr Prim p_rrcallout[] = {
    line(-34, -50, 34, -50), arc(18, -50, 50, -18, 270, 90),
    line(50, -34, 50, 22), arc(18, 4, 50, 38, 0, 90),
    line(34, 38, -10, 38), line(-10, 38, -22, 50), line(-22, 50, -34, 38),
    arc(-50, 4, -18, 38, 90, 90),
    line(-50, 22, -50, -34), arc(-50, -50, -18, -18, 180, 90),
};
constexpr Prim p_ovalcallout[] = {
    arc(-50, -50, 50, 38, 127, 334), line(-10, 37, -28, 50), line(-28, 50, -30, 29),
};
constexpr Prim p_cloud[] = {
    arc(-39, 0, -7, 31, 103, 54), arc(-47, -3, -27, 21, 97, -30),
    arc(-47, -3, -27, 21, 67, 75), arc(-47, -3, -27, 21, 142, 75),
    arc(-50, -21, -30, 2, 110, -20), arc(-50, -21, -30, 2, 90, 90),
    arc(-50, -21, -30, 2, 180, 89), arc(-40, -42, -10, -5, 162, 145),
    arc(-40, -42, -10, -5, 307, -9), arc(-19, -47, 6, -14, 213, 95),
    arc(-1, -50, 22, -17, 220, -5), arc(-1, -50, 22, -17, 215, 99),
    arc(15, -50, 39, -17, 229, -7), arc(15, -50, 39, -17, 222, 122),
    arc(19, -40, 47, -10, 292, 117), arc(19, -40, 47, -10, 49, -15),
    arc(22, -25, 49, 9, 320, 123), arc(10, -6, 36, 25, 351, -60),
    arc(10, -6, 36, 25, 291, 100), arc(10, -6, 36, 25, 31, 85),
    arc(-14, 2, 17, 36, 0, 160), arc(-14, 2, 17, 36, 160, -10),
    arc(-39, 0, -7, 31, 51, 52), arc(-36, 30, -23, 42, 280, 100),
    arc(-36, 30, -23, 42, 30, 100), arc(-39, 40, -32, 47, 320, 95),
    arc(-39, 40, -32, 47, 55, 95), arc(-43, 45, -37, 50, 300, 95),
    arc(-43, 45, -37, 50, 35, 95), arc(-43, 45, -37, 50, 130, 85),
    arc(-43, 45, -37, 50, 215, 85), arc(-39, 40, -32, 47, 150, 85),
    arc(-39, 40, -32, 47, 235, 85), arc(-36, 30, -23, 42, 120, 80),
    arc(-36, 30, -23, 42, 200, 80),
};
constexpr Prim p_heart[] = {
    bezier(-45, 2, -65, -48, -17, -71, 0, -24),
    bezier(0, -24, 17, -71, 65, -48, 45, 2),
    bezier(45, 2, 32, 35, 0, 50, 0, 50),
    bezier(0, 50, 0, 50, -32, 35, -45, 2),
};
constexpr Prim p_lightning[] = {
    line(-11, -50, 9, -22), line(9, -22, 2, -18), line(2, -18, 26, 5),
    line(26, 5, 18, 9), line(18, 9, 50, 50), line(50, 50, -3, 19),
    line(-3, 19, 6, 14), line(6, 14, -26, -5), line(-26, -5, -15, -11),
    line(-15, -11, -50, -31), line(-50, -31, -11, -50),
};

// Ordered by ShapeKind: the C++ replacement for the legacy designated
// initialisers (`[SHAPE_OVAL] = ...`), which are not valid C++.
constexpr std::array<ShapeTemplate, shapeCount> kTemplates = {
    ShapeTemplate {},              // Line
    ShapeTemplate {},              // Curve
    tmpl(p_oval),                  // Oval
    tmpl(p_rect),                  // Rect
    tmpl(p_rrect),                 // RoundRect
    ShapeTemplate {},              // Polygon
    tmpl(p_tri),                   // Triangle
    tmpl(p_rtri),                  // RightTriangle
    tmpl(p_diamond),               // Diamond
    tmpl(p_pent),                  // Pentagon
    tmpl(p_hex),                   // Hexagon
    tmpl(p_rarrow),                // RightArrow
    tmpl(p_larrow),                // LeftArrow
    tmpl(p_uarrow),                // UpArrow
    tmpl(p_darrow),                // DownArrow
    tmpl(p_star4),                 // Star4
    tmpl(p_star5),                 // Star5
    tmpl(p_star6),                 // Star6
    tmpl(p_rrcallout),             // RoundRectCallout
    tmpl(p_ovalcallout),           // OvalCallout
    tmpl(p_cloud),                 // CloudCallout
    tmpl(p_heart),                 // Heart
    tmpl(p_lightning),             // Lightning
};

} // namespace

const ShapeTemplate &shapeTemplate(ShapeKind kind)
{
    static const ShapeTemplate empty;
    const int i = int(kind);
    return (i >= 0 && i < shapeCount) ? kTemplates[size_t(i)] : empty;
}

const char *shapeName(ShapeKind kind)
{
    static const char *const names[] = {
        "Line", "Curve", "Oval", "Rectangle", "Rounded rectangle",
        "Polygon", "Triangle", "Right triangle", "Diamond", "Pentagon",
        "Hexagon", "Right arrow", "Left arrow", "Up arrow", "Down arrow",
        "Four-point star", "Five-point star", "Six-point star",
        "Rounded rectangular callout", "Oval callout", "Cloud callout",
        "Heart", "Lightning"
    };
    const int i = int(kind);
    return (i >= 0 && i < shapeCount) ? names[i] : "";
}

const char *brushName(BrushKind kind)
{
    static const char *const names[] = {
        "Brush", "Calligraphy brush 1", "Calligraphy brush 2", "Airbrush",
        "Oil brush", "Crayon", "Marker", "Natural pencil", "Watercolor brush"
    };
    const int i = int(kind);
    return (i >= 0 && i < brushCount) ? names[i] : "";
}

const char *mediaName(MediaKind kind)
{
    static const char *const names[] = {
        "No outline", "Solid color", "Crayon", "Marker", "Oil",
        "Natural pencil", "Watercolor"
    };
    const int i = int(kind);
    return (i >= 0 && i < mediaCount) ? names[i] : "";
}

void shapeBuildPath(QPainterPath &out, ShapeKind kind, QPointF start, QPointF end)
{
    out = shapePath(kind, start, end);
}

} // namespace lp
