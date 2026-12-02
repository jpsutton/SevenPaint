#include "icons.h"

#include <QGuiApplication>
#include <QPalette>
#include "theme.h"

#include <QFont>
#include <QFontDatabase>
#include <QHash>
#include <QIconEngine>
#include <QPainterPath>

#include <cmath>
#include <utility>

namespace lp {

namespace {

constexpr double kPi = 3.14159265358979323846;

QColor iconColor(int c, bool dark)
{
    double r = ((c >> 16) & 255) / 255.0;
    double g = ((c >> 8) & 255) / 255.0;
    double b = (c & 255) / 255.0;
    if (dark && 0.299 * r + 0.587 * g + 0.114 * b < 0.45) {
        r += (1 - r) * 0.55;
        g += (1 - g) * 0.55;
        b += (1 - b) * 0.55;
    }
    return QColor::fromRgbF(r, g, b);
}

void setPen(QPainter &p, int c, bool dark, qreal width = 1.0)
{
    QPen pen(iconColor(c, dark), width);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
}

void fillPath(QPainter &p, const QPainterPath &path, int c, bool dark)
{
    p.setPen(Qt::NoPen);
    p.setBrush(iconColor(c, dark));
    p.drawPath(path);
}

void strokePath(QPainter &p, const QPainterPath &path, int c, bool dark, qreal width = 1.0)
{
    p.setBrush(Qt::NoBrush);
    setPen(p, c, dark, width);
    p.drawPath(path);
}

void fillStrokePath(QPainter &p, const QPainterPath &path, int fillC, int lineC, bool dark,
                    qreal width = 1.0)
{
    p.setPen(Qt::NoPen);
    p.setBrush(iconColor(fillC, dark));
    p.drawPath(path);
    p.setBrush(Qt::NoBrush);
    setPen(p, lineC, dark, width);
    p.drawPath(path);
}

QRectF boxRect(double x, double y, double w, double h)
{
    return QRectF(x + 0.5, y + 0.5, w, h);
}

void box(QPainter &p, double x, double y, double w, double h, int fillC, int lineC, bool dark,
         qreal width = 1.0)
{
    QPainterPath path;
    path.addRect(boxRect(x, y, w, h));
    if (fillC >= 0) {
        p.setPen(Qt::NoPen);
        p.setBrush(iconColor(fillC, dark));
        p.drawPath(path);
    }
    p.setBrush(Qt::NoBrush);
    setPen(p, lineC, dark, width);
    p.drawPath(path);
}

void page(QPainter &p, double x, double y, double w, double h, bool dark)
{
    QPainterPath path;
    path.moveTo(x + 0.5, y + 0.5);
    path.lineTo(x + w - 3 + 0.5, y + 0.5);
    path.lineTo(x + w + 0.5, y + 3.5);
    path.lineTo(x + w + 0.5, y + h + 0.5);
    path.lineTo(x + 0.5, y + h + 0.5);
    path.closeSubpath();
    fillStrokePath(p, path, 0xFFFFFF, 0x6A7B95, dark);
}

// Legacy arc angles are radians, clockwise on screen. Qt is degrees, counter-clockwise.
void screenArc(QPainter &p, double cx, double cy, double r, double a1, double a2, bool negative,
              int c, bool dark, qreal width = 1.0)
{
    double sweep = a2 - a1;
    if (negative) {
        while (sweep > 0)
            sweep -= 2 * kPi;
    } else {
        while (sweep < 0)
            sweep += 2 * kPi;
    }
    const QRectF rect(cx - r, cy - r, 2 * r, 2 * r);
    p.setBrush(Qt::NoBrush);
    setPen(p, c, dark, width);
    p.drawArc(rect, qRound(-a1 * 180.0 / kPi * 16.0), qRound(-sweep * 180.0 / kPi * 16.0));
}

void pencilShape(QPainter &p, double s, bool dark)
{
    // diagonal pencil from bottom-left to top-right
    p.save();
    p.translate(8, 8);
    p.rotate(-45);
    p.scale(s, s);

    QPainterPath body;
    body.addRect(QRectF(-4, -1.8, 8, 3.6));
    fillStrokePath(p, body, 0xF2C230, 0x8A6A10, dark);

    QPainterPath tipEnd;
    tipEnd.addRect(QRectF(4, -1.8, 2, 3.6));
    fillStrokePath(p, tipEnd, 0xE58A9B, 0x8A6A10, dark);

    QPainterPath point;
    point.moveTo(-4, -1.8);
    point.lineTo(-7, 0);
    point.lineTo(-4, 1.8);
    point.closeSubpath();
    fillStrokePath(p, point, 0xF5DEB3, 0x8A6A10, dark);

    QPainterPath lead;
    lead.moveTo(-6, -0.6);
    lead.lineTo(-7, 0);
    lead.lineTo(-6, 0.6);
    lead.closeSubpath();
    fillPath(p, lead, 0x333333, dark);

    p.restore();
}

void magnifier(QPainter &p, double cx, double cy, double r, bool dark)
{
    p.setBrush(Qt::NoBrush);
    setPen(p, 0x7A5A2A, dark, 2.2);
    p.drawLine(QPointF(cx + r * 0.7, cy + r * 0.7), QPointF(cx + r * 1.9, cy + r * 1.9));

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(204, 235, 255, 230));
    p.drawEllipse(QPointF(cx, cy), r, r);
    p.setBrush(Qt::NoBrush);
    setPen(p, 0x40608A, dark, 1.2);
    p.drawEllipse(QPointF(cx, cy), r, r);
}

void arrowCurve(QPainter &p, bool cw, bool dark)
{
    screenArc(p, 8, 9, 4.5, cw ? kPi : 0, cw ? 2 * kPi * 0.95 : kPi * 1.05, !cw, 0x2D6FC4, dark, 1.8);

    const double ex = cw ? 12.4 : 3.6;
    QPainterPath head;
    head.moveTo(ex - 2.5, 7.5);
    head.lineTo(ex + 2.5, 7.5);
    head.lineTo(ex, 11);
    head.closeSubpath();
    fillPath(p, head, 0x2D6FC4, dark);
}

void bucket(QPainter &p, bool dark)
{
    p.save();
    p.translate(7, 8);
    p.rotate(-0.6 * 180.0 / kPi);
    QPainterPath can;
    can.addRect(QRectF(-4, -3, 8, 8));
    fillStrokePath(p, can, 0xDDE6F2, 0x50607A, dark);
    p.restore();

    QPainterPath drop;
    drop.moveTo(12, 9);
    drop.cubicTo(15, 11, 15, 14, 13.5, 14.5);
    drop.cubicTo(12, 14.5, 11.5, 12, 12, 9);
    fillPath(p, drop, 0x2D6FC4, dark);
}

void pickerShape(QPainter &p, bool dark)
{
    p.save();
    p.translate(8, 8);
    p.rotate(-45);
    QPainterPath handle;
    handle.addRect(QRectF(-6.5, -0.8, 8, 1.6));
    fillStrokePath(p, handle, 0xC8D8EE, 0x40608A, dark);
    p.setPen(Qt::NoPen);
    p.setBrush(iconColor(0x404040, dark));
    p.drawRect(QRectF(1.5, -2.2, 5, 4.4));
    p.restore();
}

void eraserShape(QPainter &p, bool dark)
{
    p.save();
    p.translate(8, 9);
    p.rotate(-0.5 * 180.0 / kPi);
    QPainterPath white;
    white.addRect(QRectF(-6, -3, 6, 6));
    fillStrokePath(p, white, 0xF4F4F4, 0x6A7B95, dark);
    QPainterPath pink;
    pink.addRect(QRectF(0, -3, 6, 6));
    fillStrokePath(p, pink, 0xE0607E, 0x8A3040, dark);
    p.restore();
}

void brushesShape(QPainter &p, bool dark)
{
    p.save();
    p.translate(9, 7);
    p.rotate(-45);
    p.setPen(Qt::NoPen);
    p.setBrush(iconColor(0xA0522D, dark));
    p.drawRect(QRectF(-1, -1.3, 9, 2.6));
    p.setBrush(iconColor(0xB0B8C0, dark));
    p.drawRect(QRectF(-3, -1.6, 2.2, 3.2));
    QPainterPath bristles;
    bristles.moveTo(-3, -1.6);
    bristles.cubicTo(-6, -1.6, -8, 0, -9, 0);
    bristles.cubicTo(-8, 0.5, -6, 1.6, -3, 1.6);
    bristles.closeSubpath();
    fillPath(p, bristles, 0x2D6FC4, dark);
    p.restore();
}

void textGlyph(QPainter &p, const QString &text, double x, double y, double px, int c, bool dark,
               bool bold = true)
{
    QFont f = QFont(textFontFamily());
    f.setPixelSize(qMax(1, qRound(px)));
    f.setBold(bold);
    QPainterPath path;
    path.addText(QPointF(x, y), f, text);
    fillPath(p, path, c, dark);
}

enum class IconId {
    Paste, Cut, Copy, Select, SelectFree, SelectAll, InvertSel, Delete, Transparent, Crop,
    Resize, Rotate, RotateLeft, Rotate180, FlipV, FlipH, Pencil, Fill, Text, Eraser, Picker,
    Zoom, ZoomIn, ZoomOut, Zoom100, Brushes, Shapes, Outline, ShapeFill, Size, EditColors, Save, Undo,
    Redo, New, Open, SaveAs, Print, Scanner, Email, Wallpaper, Properties, About, Exit, Rulers,
    Grid, StatusBar, FullScreen, Thumbnail, Opaque, Transp, File, Count
};

struct Entry {
    const char *name;
    IconId id;
};

// Order matches the legacy icon list: 57 names, aliases share an id.
constexpr Entry kEntries[] = {
    { "paste", IconId::Paste }, { "cut", IconId::Cut }, { "copy", IconId::Copy },
    { "select", IconId::Select }, { "select-rect", IconId::Select },
    { "select-free", IconId::SelectFree }, { "select-all", IconId::SelectAll },
    { "invert-sel", IconId::InvertSel }, { "delete", IconId::Delete },
    { "transparent", IconId::Transparent }, { "crop", IconId::Crop },
    { "resize", IconId::Resize }, { "rotate", IconId::Rotate },
    { "rotate-r", IconId::Rotate }, { "rotate-l", IconId::RotateLeft },
    { "rotate-180", IconId::Rotate180 }, { "flip-v", IconId::FlipV },
    { "flip-h", IconId::FlipH }, { "pencil", IconId::Pencil },
    { "cur-pencil", IconId::Pencil }, { "fill", IconId::Fill }, { "cur-fill", IconId::Fill },
    { "text", IconId::Text }, { "eraser", IconId::Eraser }, { "picker", IconId::Picker },
    { "cur-picker", IconId::Picker }, { "zoom", IconId::Zoom }, { "cur-zoom", IconId::Zoom },
    { "zoom-in", IconId::ZoomIn }, { "zoom-out", IconId::ZoomOut },
    { "zoom-100", IconId::Zoom100 }, { "brushes", IconId::Brushes },
    { "brushes", IconId::Brushes }, { "shape", IconId::Shapes }, { "shapes", IconId::Shapes },
    { "outline", IconId::Outline }, { "shapefill", IconId::ShapeFill }, { "size", IconId::Size },
    { "edit-colors", IconId::EditColors }, { "save", IconId::Save }, { "undo", IconId::Undo },
    { "redo", IconId::Redo }, { "new", IconId::New }, { "open", IconId::Open },
    { "saveas", IconId::SaveAs }, { "print", IconId::Print }, { "scanner", IconId::Scanner },
    { "email", IconId::Email }, { "wallpaper", IconId::Wallpaper },
    { "properties", IconId::Properties }, { "about", IconId::About }, { "exit", IconId::Exit },
    { "rulers", IconId::Rulers }, { "grid", IconId::Grid }, { "statusbar", IconId::StatusBar },
    { "fullscreen", IconId::FullScreen }, { "thumbnail", IconId::Thumbnail },
    { "opaque", IconId::Opaque }, { "transp", IconId::Transp }, { "file", IconId::File },
};

const QHash<QString, IconId> &iconTable()
{
    static const QHash<QString, IconId> table = [] {
        QHash<QString, IconId> t;
        t.reserve(int(sizeof(kEntries) / sizeof(kEntries[0])));
        for (const Entry &e : kEntries)
            t.insert(QString::fromLatin1(e.name), e.id);
        return t;
    }();
    return table;
}

void drawBody(QPainter &p, IconId id, bool dark)
{
    switch (id) {
    case IconId::Paste:
        box(p, 2, 2, 10, 12, 0xC69C5D, 0x7A5A2A, dark);
        box(p, 4.5, 1, 5, 2.5, 0xC0C8D4, 0x50607A, dark);
        page(p, 7, 6, 7, 9, dark);
        break;
    case IconId::Cut: {
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x50607A, dark, 1.3);
        p.drawLine(QPointF(5, 1), QPointF(10, 10));
        p.drawLine(QPointF(11, 1), QPointF(6, 10));
        setPen(p, 0x2D6FC4, dark, 1.3);
        p.drawEllipse(QPointF(5, 12.5), 2.3, 2.3);
        p.drawEllipse(QPointF(11, 12.5), 2.3, 2.3);
        break;
    }
    case IconId::Copy:
        page(p, 1.5, 1.5, 8, 10, dark);
        page(p, 6, 4.5, 8, 10, dark);
        break;
    case IconId::Select: {
        QPen pen(iconColor(0x2050A0, dark), 1);
        pen.setDashPattern({ 1.5, 1.5 });
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF(2.5, 3.5, 11, 9));
        break;
    }
    case IconId::SelectFree: {
        QPen pen(iconColor(0x2050A0, dark), 1);
        pen.setDashPattern({ 1.5, 1.5 });
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        QPainterPath path;
        path.moveTo(3, 6);
        path.cubicTo(3, 1, 12, 1, 13, 5);
        path.cubicTo(14, 9, 9, 8, 10, 12);
        path.cubicTo(10, 15, 3, 14, 3, 6);
        p.drawPath(path);
        break;
    }
    case IconId::SelectAll:
        box(p, 2, 2, 12, 12, 0xD6E6FA, 0x2050A0, dark);
        break;
    case IconId::InvertSel:
        box(p, 2, 2, 12, 12, 0xD6E6FA, 0x2050A0, dark);
        box(p, 5, 5, 6, 6, 0xFFFFFF, 0x2050A0, dark);
        break;
    case IconId::Delete:
        p.setBrush(Qt::NoBrush);
        setPen(p, 0xC0392B, dark, 2.2);
        p.drawLine(QPointF(4, 4), QPointF(12, 12));
        p.drawLine(QPointF(12, 4), QPointF(4, 12));
        break;
    case IconId::Transparent:
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) {
                p.fillRect(QRectF(2 + x * 3, 2 + y * 3, 3, 3),
                           iconColor((x + y) & 1 ? 0xC8C8C8 : 0xFFFFFF, dark));
            }
        }
        box(p, 2, 2, 12, 12, -1, 0x6A7B95, dark);
        break;
    case IconId::Crop: {
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x50607A, dark, 2);
        QPainterPath path;
        path.moveTo(4, 1);
        path.lineTo(4, 12);
        path.lineTo(15, 12);
        path.moveTo(1, 4);
        path.lineTo(12, 4);
        path.lineTo(12, 15);
        p.drawPath(path);
        break;
    }
    case IconId::Resize:
        box(p, 1, 5, 8, 8, 0xD6E6FA, 0x50607A, dark);
        box(p, 4, 2, 11, 11, -1, 0x2D6FC4, dark);
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x2D6FC4, dark);
        p.drawLine(QPointF(9, 7), QPointF(13, 3));
        break;
    case IconId::Rotate:
        box(p, 4, 6, 8, 8, 0xD6E6FA, 0x50607A, dark);
        arrowCurve(p, true, dark);
        break;
    case IconId::RotateLeft:
        box(p, 4, 6, 8, 8, 0xD6E6FA, 0x50607A, dark);
        arrowCurve(p, false, dark);
        break;
    case IconId::Rotate180:
        box(p, 4, 6, 8, 8, 0xD6E6FA, 0x50607A, dark);
        screenArc(p, 8, 8, 6, kPi * 1.1, kPi * 2.6, false, 0x2D6FC4, dark, 1.6);
        break;
    case IconId::FlipV: {
        QPainterPath up;
        up.moveTo(3, 7);
        up.lineTo(13, 7);
        up.lineTo(8, 1.5);
        up.closeSubpath();
        fillPath(p, up, 0x2D6FC4, dark);
        QPainterPath down;
        down.moveTo(3, 9);
        down.lineTo(13, 9);
        down.lineTo(8, 14.5);
        down.closeSubpath();
        strokePath(p, down, 0x50607A, dark);
        break;
    }
    case IconId::FlipH: {
        QPainterPath left;
        left.moveTo(7, 3);
        left.lineTo(7, 13);
        left.lineTo(1.5, 8);
        left.closeSubpath();
        fillPath(p, left, 0x2D6FC4, dark);
        QPainterPath right;
        right.moveTo(9, 3);
        right.lineTo(9, 13);
        right.lineTo(14.5, 8);
        right.closeSubpath();
        strokePath(p, right, 0x50607A, dark);
        break;
    }
    case IconId::Pencil:
        pencilShape(p, 1.0, dark);
        break;
    case IconId::Fill:
        bucket(p, dark);
        break;
    case IconId::Text:
        textGlyph(p, QStringLiteral("A"), 2.5, 13.5, 14, 0x2050A0, dark);
        break;
    case IconId::Eraser:
        eraserShape(p, dark);
        break;
    case IconId::Picker:
        pickerShape(p, dark);
        break;
    case IconId::Zoom:
        magnifier(p, 6.5, 6.5, 4.2, dark);
        break;
    case IconId::ZoomIn:
    case IconId::ZoomOut: {
        magnifier(p, 6.5, 6.5, 4.6, dark);
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x1A3A6A, dark, 1.5);
        p.drawLine(QPointF(4.3, 6.5), QPointF(8.7, 6.5));
        if (id == IconId::ZoomIn)
            p.drawLine(QPointF(6.5, 4.3), QPointF(6.5, 8.7));
        break;
    }
    case IconId::Zoom100:
        magnifier(p, 6.5, 6.5, 4.8, dark);
        textGlyph(p, QStringLiteral("100"), 2.7, 8.1, 4.5, 0x1A3A6A, dark);
        break;
    case IconId::Brushes:
        brushesShape(p, dark);
        break;
    case IconId::Shapes:
        setPen(p, 0x2050A0, dark, 0.8);
        p.setBrush(iconColor(0x9EC4EA, dark));
        for (int i = 0; i < 9; ++i) {
            const QRectF cell(1.0 + (i % 3) * 4.8, 1.0 + (i / 3) * 4.8, 4.2, 4.2);
            switch (i % 5) {
            case 0: p.drawEllipse(cell); break;
            case 1: p.drawRect(cell); break;
            case 2: {
                QPainterPath tri;
                tri.moveTo(cell.center().x(), cell.top());
                tri.lineTo(cell.bottomRight());
                tri.lineTo(cell.bottomLeft());
                tri.closeSubpath();
                p.drawPath(tri);
                break;
            }
            case 3: {
                QPainterPath diamond;
                diamond.moveTo(cell.center().x(), cell.top());
                diamond.lineTo(cell.right(), cell.center().y());
                diamond.lineTo(cell.center().x(), cell.bottom());
                diamond.lineTo(cell.left(), cell.center().y());
                diamond.closeSubpath();
                p.drawPath(diamond);
                break;
            }
            default:
                p.drawRoundedRect(cell, 1.0, 1.0);
                break;
            }
        }
        break;
    case IconId::Outline: {
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x2D6FC4, dark, 1.5);
        p.drawRect(QRectF(2.5, 3.5, 11, 9));
        break;
    }
    case IconId::ShapeFill:
        box(p, 2, 3, 11, 9, 0x6FA8E8, 0x2050A0, dark);
        break;
    case IconId::Size:
        p.setPen(Qt::NoPen);
        p.setBrush(iconColor(0x202020, dark));
        p.drawRect(QRectF(2, 2.5, 12, 1));
        p.drawRect(QRectF(2, 5.5, 12, 2));
        p.drawRect(QRectF(2, 9.5, 12, 4));
        break;
    case IconId::EditColors: {
        static const int cols[] = { 0xED1C24, 0xFFF200, 0x22B14C, 0x00A2E8, 0x3F48CC, 0xA349A4 };
        for (int i = 0; i < 6; i++) {
            double a = i * kPi / 3;
            p.setPen(Qt::NoPen);
            p.setBrush(iconColor(cols[i], dark));
            p.drawEllipse(QPointF(8 + std::cos(a) * 3.3, 8 + std::sin(a) * 3.3), 2.8, 2.8);
        }
        break;
    }
    case IconId::Save:
        box(p, 1.5, 1.5, 13, 13, 0x4A7CC0, 0x1A3A6A, dark);
        box(p, 4, 1.5, 8, 5, 0xFFFFFF, 0x1A3A6A, dark);
        box(p, 4, 9.5, 8, 5, 0xD0D8E4, 0x1A3A6A, dark);
        break;
    case IconId::Undo:
    case IconId::Redo: {
        const bool undo = id == IconId::Undo;
        if (undo)
            screenArc(p, 9, 9, 4.5, kPi * 1.15, kPi * 2.5, false, 0x2D6FC4, dark, 2);
        else
            screenArc(p, 7, 9, 4.5, -kPi * 0.15, -kPi * 1.5, true, 0x2D6FC4, dark, 2);
        const double x = undo ? 3 : 13;
        QPainterPath head;
        head.moveTo(x, 3);
        head.lineTo(x + (undo ? 5 : -5), 6.5);
        head.lineTo(x, 9);
        head.closeSubpath();
        fillPath(p, head, 0x2D6FC4, dark);
        break;
    }
    case IconId::New:
        page(p, 3, 1.5, 10, 13, dark);
        break;
    case IconId::Open: {
        QPainterPath folder;
        folder.moveTo(1.5, 4.5);
        folder.lineTo(6, 4.5);
        folder.lineTo(7, 5.5);
        folder.lineTo(13.5, 5.5);
        folder.lineTo(13.5, 13.5);
        folder.lineTo(1.5, 13.5);
        folder.closeSubpath();
        fillStrokePath(p, folder, 0xF0C860, 0x8A6A10, dark);
        break;
    }
    case IconId::SaveAs:
        box(p, 1.5, 1.5, 11, 11, 0x4A7CC0, 0x1A3A6A, dark);
        box(p, 3.5, 1.5, 7, 4, 0xFFFFFF, 0x1A3A6A, dark);
        pencilShape(p, 0.55, dark);
        break;
    case IconId::Print:
        box(p, 4, 1.5, 8, 5, 0xFFFFFF, 0x50607A, dark);
        box(p, 1.5, 6.5, 13, 6, 0xB0BCCC, 0x50607A, dark);
        box(p, 4, 10.5, 8, 4, 0xFFFFFF, 0x50607A, dark);
        break;
    case IconId::Scanner:
        box(p, 1.5, 7.5, 13, 5, 0xB0BCCC, 0x50607A, dark);
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x50607A, dark);
        p.drawLine(QPointF(2, 7), QPointF(13, 3));
        break;
    case IconId::Email: {
        box(p, 1.5, 3.5, 13, 9, 0xFFFFFF, 0x50607A, dark);
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x50607A, dark);
        QPainterPath flap;
        flap.moveTo(2, 4);
        flap.lineTo(8, 9);
        flap.lineTo(14, 4);
        p.drawPath(flap);
        break;
    }
    case IconId::Wallpaper: {
        box(p, 1.5, 2.5, 13, 9, 0x6FA8E8, 0x50607A, dark);
        QPainterPath hills;
        hills.moveTo(2, 11);
        hills.lineTo(6, 6);
        hills.lineTo(9, 9);
        hills.lineTo(11, 7);
        hills.lineTo(14, 11);
        hills.closeSubpath();
        fillPath(p, hills, 0x22B14C, dark);
        box(p, 6, 12, 4, 2, 0xB0BCCC, 0x50607A, dark);
        break;
    }
    case IconId::Properties:
        page(p, 2, 1.5, 11, 13, dark);
        p.setPen(Qt::NoPen);
        p.setBrush(iconColor(0x2D6FC4, dark));
        for (int i = 0; i < 4; i++)
            p.drawRect(QRectF(4, 4 + i * 2.5, 7, 1));
        break;
    case IconId::About:
        p.setPen(Qt::NoPen);
        p.setBrush(iconColor(0x2D6FC4, dark));
        p.drawEllipse(QPointF(8, 8), 6.5, 6.5);
        textGlyph(p, QStringLiteral("i"), 6.3, 12, 10, 0xFFFFFF, dark);
        break;
    case IconId::Exit:
        box(p, 1.5, 1.5, 9, 13, 0xE8ECF2, 0x50607A, dark);
        p.setBrush(Qt::NoBrush);
        setPen(p, 0xC0392B, dark, 1.6);
        p.drawLine(QPointF(7, 8), QPointF(15, 8));
        {
            QPainterPath arrow;
            arrow.moveTo(12, 5);
            arrow.lineTo(15, 8);
            arrow.lineTo(12, 11);
            p.drawPath(arrow);
        }
        break;
    case IconId::Rulers:
        box(p, 1.5, 1.5, 13, 3, 0xF5E6B0, 0x7A5A2A, dark);
        box(p, 1.5, 1.5, 3, 13, 0xF5E6B0, 0x7A5A2A, dark);
        break;
    case IconId::Grid: {
        p.setBrush(Qt::NoBrush);
        setPen(p, 0x6A7B95, dark);
        QPainterPath lines;
        for (int i = 0; i < 5; i++) {
            lines.moveTo(1.5 + i * 3.25, 1.5);
            lines.lineTo(1.5 + i * 3.25, 14.5);
            lines.moveTo(1.5, 1.5 + i * 3.25);
            lines.lineTo(14.5, 1.5 + i * 3.25);
        }
        p.drawPath(lines);
        break;
    }
    case IconId::StatusBar:
        box(p, 1.5, 1.5, 13, 13, 0xFFFFFF, 0x6A7B95, dark);
        box(p, 1.5, 11.5, 13, 3, 0xC8D4E6, 0x6A7B95, dark);
        break;
    case IconId::FullScreen:
        box(p, 1.5, 2.5, 13, 11, 0x202020, 0x50607A, dark);
        box(p, 4, 5, 8, 6, 0x6FA8E8, 0x6FA8E8, dark);
        break;
    case IconId::Thumbnail:
        box(p, 1.5, 1.5, 13, 13, 0xFFFFFF, 0x6A7B95, dark);
        box(p, 7.5, 7.5, 6, 6, 0x6FA8E8, 0x2050A0, dark);
        break;
    case IconId::Opaque:
        box(p, 1.5, 2.5, 13, 11, 0xFFFFFF, 0x6A7B95, dark);
        textGlyph(p, QStringLiteral("A"), 4.5, 11.5, 10, 0x2050A0, dark);
        break;
    case IconId::Transp:
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) {
                p.fillRect(QRectF(2 + x * 3, 3 + y * 2.5, 3, 2.5),
                           iconColor((x + y) & 1 ? 0xD0D0D0 : 0xFFFFFF, dark));
            }
        }
        textGlyph(p, QStringLiteral("A"), 4.5, 11.5, 10, 0x2050A0, dark);
        break;
    case IconId::File:
        page(p, 2, 1.5, 9, 12, dark);
        p.setPen(Qt::NoPen);
        p.setBrush(iconColor(0x2D6FC4, dark));
        p.drawRect(QRectF(9, 8, 6, 6));
        break;
    default:
        box(p, 2, 2, 12, 12, 0xEEEEEE, 0x999999, dark);
        break;
    }
}

// Greyed, half-transparent version used for disabled ribbon commands.
QPixmap disabledPixmap(const QPixmap &source)
{
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const int g = qGray(line[x]);
            const int lifted = 128 + g / 2;
            line[x] = qRgba(lifted, lifted, lifted, qAlpha(line[x]) * 3 / 5);
        }
    }
    QPixmap out = QPixmap::fromImage(image);
    out.setDevicePixelRatio(source.devicePixelRatio());
    return out;
}

// Icons follow the application palette when it is dark, so an icon created
// before the theme is applied still gets the dark-mode lift.
bool applicationIsDark()
{
    return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
}

class IconEngine final : public QIconEngine {
public:
    IconEngine(QString name, int size, bool dark)
        : m_name(std::move(name)), m_size(size), m_dark(dark)
    {
    }

    QIconEngine *clone() const override { return new IconEngine(*this); }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, painter->device()
                                                   ? painter->device()->devicePixelRatioF()
                                                   : 1.0));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state,
                        qreal scale) override
    {
        Q_UNUSED(state)
        const int edge = size.isEmpty() ? m_size : qMin(size.width(), size.height());
        QPixmap pm = iconPixmap(m_name, edge, effectiveDark(), scale);
        if (mode == QIcon::Disabled)
            pm = disabledPixmap(pm);
        return pm;
    }

    bool effectiveDark() const { return m_dark || applicationIsDark(); }

    QString key() const override
    {
        return QStringLiteral("sevenpaint-icon:%1:%2:%3")
            .arg(m_name)
            .arg(m_size)
            .arg(m_dark ? 1 : 0);
    }

private:
    QString m_name;
    int m_size;
    bool m_dark;
};

} // namespace

QStringList iconNames()
{
    QStringList names;
    names.reserve(int(sizeof(kEntries) / sizeof(kEntries[0])));
    for (const Entry &e : kEntries)
        names.append(QString::fromLatin1(e.name));
    return names;
}

void drawIcon(QPainter &painter, const QString &name, int size, bool dark)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.scale(size / 16.0, size / 16.0);
    painter.setPen(QPen(Qt::black, 1, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    const auto it = iconTable().constFind(name);
    drawBody(painter, it != iconTable().constEnd() ? it.value() : IconId::Count, dark);

    painter.restore();
}

QString iconCacheKey(const QString &name, int size, bool dark, qreal dpr)
{
    return QStringLiteral("%1|%2|%3|%4").arg(name).arg(size).arg(dark ? 1 : 0).arg(dpr, 0, 'g', 4);
}

QPixmap iconPixmap(const QString &name, int size, bool dark, qreal dpr)
{
    static QHash<QString, QPixmap> cache;
    const QString key = iconCacheKey(name, size, dark, dpr);
    const auto it = cache.constFind(key);
    if (it != cache.constEnd())
        return it.value();

    QPixmap pixmap(QSize(qRound(size * dpr), qRound(size * dpr)));
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    drawIcon(painter, name, size, dark);
    painter.end();
    cache.insert(key, pixmap);
    return pixmap;
}

QIcon icon(const QString &name, int size, bool dark)
{
    return QIcon(new IconEngine(name, size, dark));
}

} // namespace lp
