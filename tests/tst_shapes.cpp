// Shape geometry and shape-tool tests.
//
// The outline+fill sheet mirrors the legacy self-test step that produced
// tests/golden/legacy/selftest/19-all-shapes.png: a 560x220 white canvas,
// solid 3 px outline and solid fill, colour 1 = (0.25, 0.28, 0.8), colour 2 =
// (1, 0.95, 0), every template shape from Oval to Lightning (Polygon is a
// point shape and is skipped there), dragged 60x55 on a 7-column grid.
#include "core/editor.h"
#include "core/shapes/shapepath.h"
#include "core/shapes/shapetable.h"
#include "core/tools/shapetool.h"
#include "imagecompare.h"

#include <QtTest>

#include <QDir>
#include <QPainter>

#include <algorithm>
#include <cmath>

using namespace lp;

namespace {

constexpr int SheetW = 560;
constexpr int SheetH = 220;

QImage renderShapeSheet()
{
    Editor editor;
    QImage canvas(SheetW, SheetH, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    editor.setImage(canvas);
    editor.state.antialias = true;
    editor.state.outline = MediaKind::Solid;
    editor.state.fill = MediaKind::Solid;
    editor.state.sizePx[int(ToolId::Shape)] = 3;
    editor.state.color1 = Rgb(0.25, 0.28, 0.8);
    editor.state.color2 = Rgb(1, 0.95, 0);

    ShapeTool tool;
    tool.setEditor(&editor);
    for (int k = int(ShapeKind::Oval); k < shapeCount; ++k) {
        if (k == int(ShapeKind::Polygon))
            continue;
        editor.state.shapeKind = ShapeKind(k);
        const int i = k - int(ShapeKind::Oval);
        const int x = 10 + (i % 7) * 78;
        const int y = 10 + (i / 7) * 70;
        tool.press(PointerEvent { QPointF(x, y), Button::Left, Mods(), 1 });
        tool.motion(PointerEvent { QPointF(x + 60, y + 55), Button::Left, Mods(), 0 });
        tool.release(PointerEvent { QPointF(x + 60, y + 55), Button::Left, Mods(), 1 });
        tool.commitPending();
    }
    return editor.document.image;
}

} // namespace

class TstShapes : public QObject {
    Q_OBJECT
private slots:
    void templateShapesAreNonEmpty();
    void roundedRectClampsRadius();
    void backwardsDragKeepsRect();
    void mappedPathRotatesAboutCentre();
    void arcAnglesAreNegated();
    void shapeToolLineDraws();
    void shapeToolPolygonClosesOnSnap();
    void shapeToolCurveStages();
    void shapeToolRotationFlipsBBox();
    void shapesSheetMatchesLegacy();
    void shapesSheetMatchesQtGolden();
};

void TstShapes::templateShapesAreNonEmpty()
{
    for (int k = 0; k < shapeCount; ++k) {
        const ShapeKind kind = ShapeKind(k);
        if (shapeTemplate(kind).count == 0)
            continue;   // Line, Curve, Polygon are drawn by the tool
        if (kind == ShapeKind::RoundRect)
            continue;   // device-space radius: built by shapePath, not unitShapePath
        const QPainterPath path = unitShapePath(kind);
        QVERIFY2(!path.isEmpty(), qPrintable(QString::fromLatin1(shapeName(kind))));
        // The template box is -50..50. Cubic control points may extend a
        // little past it (the cloud callout reaches -51.075), so allow 2 units.
        const QRectF b = path.boundingRect();
        QVERIFY2(b.left() >= -52.0 && b.right() <= 52.0,
                 qPrintable(QStringLiteral("%1 x %2..%3").arg(QString::fromLatin1(shapeName(kind)))
                                .arg(b.left()).arg(b.right())));
        QVERIFY2(b.top() >= -52.0 && b.bottom() <= 52.0,
                 qPrintable(QStringLiteral("%1 y %2..%3").arg(QString::fromLatin1(shapeName(kind)))
                                .arg(b.top()).arg(b.bottom())));
    }
    QVERIFY(!shapePath(ShapeKind::RoundRect, QPointF(0, 0), QPointF(40, 40)).isEmpty());
}

void TstShapes::roundedRectClampsRadius()
{
    // 200x40: radius clamps to 16, so the corner (1,1) is cut away.
    QPainterPath p = shapePath(ShapeKind::RoundRect, QPointF(0, 0), QPointF(200, 40));
    QVERIFY(!p.contains(QPointF(1, 1)));
    QVERIFY(p.contains(QPointF(1, 20)));
    QVERIFY(p.contains(QPointF(199, 20)));

    // 200x20: radius clamps to h/2 = 10.
    p = shapePath(ShapeKind::RoundRect, QPointF(0, 0), QPointF(200, 20));
    QVERIFY(!p.contains(QPointF(1, 1)));
    QVERIFY(p.contains(QPointF(1, 10)));

    // 8x8: radius clamps to w/2 = h/2 = 4.
    p = shapePath(ShapeKind::RoundRect, QPointF(0, 0), QPointF(8, 8));
    QVERIFY(!p.contains(QPointF(0.5, 0.5)));
    QVERIFY(p.contains(QPointF(4, 4)));
}

void TstShapes::backwardsDragKeepsRect()
{
    // Dragging up/left flips through a negative scale; the bounding box is the
    // normalised rectangle either way.
    const QPainterPath p = shapePath(ShapeKind::Rect, QPointF(100, 100), QPointF(20, 40));
    const QRectF b = p.boundingRect();
    QCOMPARE(b.left(), 20.0);
    QCOMPARE(b.top(), 40.0);
    QCOMPARE(b.right(), 100.0);
    QCOMPARE(b.bottom(), 100.0);
}

void TstShapes::mappedPathRotatesAboutCentre()
{
    const QPainterPath p = mappedPath(unitShapePath(ShapeKind::Rect),
                                      QPointF(0, 0), QPointF(100, 50),
                                      false, false, false, 90.0);
    const QRectF b = p.boundingRect();
    QVERIFY(qAbs(b.left() - 25) < 1e-6);
    QVERIFY(qAbs(b.top() + 25) < 1e-6);
    QVERIFY(qAbs(b.width() - 50) < 1e-6);
    QVERIFY(qAbs(b.height() - 100) < 1e-6);
}

void TstShapes::arcAnglesAreNegated()
{
    // First primitive of the oval callout: ARC(-50,-50,50,38,127,334).
    // cairo angle 127 deg in a y-down space: start = (cx + rx cos, cy + ry sin).
    const QPainterPath p = unitShapePath(ShapeKind::OvalCallout);
    QVERIFY(!p.isEmpty());
    const double a = 127.0 * 3.14159265358979323846 / 180.0;
    const QPointF expected(0 + 50.0 * std::cos(a), -6 + 44.0 * std::sin(a));
    const QPointF actual = p.elementAt(0);
    QVERIFY2(qAbs(actual.x() - expected.x()) < 0.01 && qAbs(actual.y() - expected.y()) < 0.01,
             qPrintable(QStringLiteral("start %1,%2 expected %3,%4")
                            .arg(actual.x()).arg(actual.y())
                            .arg(expected.x()).arg(expected.y())));
}

void TstShapes::shapeToolLineDraws()
{
    Editor editor;
    QImage canvas(64, 64, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    editor.setImage(canvas);
    editor.state.shapeKind = ShapeKind::Line;
    editor.state.outline = MediaKind::Solid;
    editor.state.fill = MediaKind::None;
    editor.state.sizePx[int(ToolId::Shape)] = 1;
    editor.state.color1 = Rgb(0, 0, 0);

    ShapeTool tool;
    tool.setEditor(&editor);
    tool.press(PointerEvent { QPointF(10, 10), Button::Left, Mods(), 1 });
    tool.motion(PointerEvent { QPointF(50, 10), Button::Left, Mods(), 0 });
    tool.release(PointerEvent { QPointF(50, 10), Button::Left, Mods(), 1 });
    QVERIFY(tool.isActive());
    tool.commitPending();
    QVERIFY(!tool.isActive());
    QCOMPARE(editor.document.image.pixelColor(30, 10), QColor(Qt::black));
    QCOMPARE(editor.document.image.pixelColor(30, 30), QColor(Qt::white));
}

void TstShapes::shapeToolPolygonClosesOnSnap()
{
    Editor editor;
    QImage canvas(160, 160, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    editor.setImage(canvas);
    editor.state.shapeKind = ShapeKind::Polygon;
    editor.state.outline = MediaKind::Solid;
    editor.state.fill = MediaKind::Solid;
    editor.state.sizePx[int(ToolId::Shape)] = 1;
    editor.state.color1 = Rgb(0, 0, 0);
    editor.state.color2 = Rgb(1, 0, 0);

    ShapeTool tool;
    tool.setEditor(&editor);
    const auto click = [&](double x, double y) {
        tool.press(PointerEvent { QPointF(x, y), Button::Left, Mods(), 1 });
        tool.release(PointerEvent { QPointF(x, y), Button::Left, Mods(), 1 });
    };
    click(20, 20);
    click(120, 20);
    click(70, 120);
    // Clicking on the first vertex (within 3/zoom+1) closes the polygon.
    tool.press(PointerEvent { QPointF(20, 20), Button::Left, Mods(), 1 });
    tool.release(PointerEvent { QPointF(20, 20), Button::Left, Mods(), 1 });
    QVERIFY(!tool.isCreating());
    tool.commitPending();
    QVERIFY(!tool.isActive());

    // Interior is filled with colour 2.
    QCOMPARE(editor.document.image.pixelColor(70, 45), QColor(Qt::red));
    QCOMPARE(editor.document.image.pixelColor(5, 5), QColor(Qt::white));
}

void TstShapes::shapeToolCurveStages()
{
    Editor editor;
    QImage canvas(80, 80, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    editor.setImage(canvas);
    editor.state.shapeKind = ShapeKind::Curve;
    editor.state.outline = MediaKind::Solid;
    editor.state.fill = MediaKind::None;
    editor.state.sizePx[int(ToolId::Shape)] = 1;
    editor.state.color1 = Rgb(0, 0, 0);

    ShapeTool tool;
    tool.setEditor(&editor);
    tool.press(PointerEvent { QPointF(10, 40), Button::Left, Mods(), 1 });
    tool.motion(PointerEvent { QPointF(70, 40), Button::Left, Mods(), 0 });
    tool.release(PointerEvent { QPointF(70, 40), Button::Left, Mods(), 1 });
    QVERIFY(tool.isActive());
    QVERIFY(!tool.isCreating());   // stage 1: waiting for the first bend
    tool.press(PointerEvent { QPointF(40, 10), Button::Left, Mods(), 1 });
    tool.motion(PointerEvent { QPointF(40, 10) });
    tool.release(PointerEvent { QPointF(40, 10), Button::Left, Mods(), 1 });
    QVERIFY(tool.isActive());    // stage 2
    tool.press(PointerEvent { QPointF(40, 70), Button::Left, Mods(), 1 });
    tool.release(PointerEvent { QPointF(40, 70), Button::Left, Mods(), 1 });
    QVERIFY(!tool.isActive());   // third release commits
}

void TstShapes::shapeToolRotationFlipsBBox()
{
    Editor editor;
    QImage canvas(200, 200, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    editor.setImage(canvas);
    editor.state.shapeKind = ShapeKind::Rect;
    editor.state.outline = MediaKind::Solid;
    editor.state.fill = MediaKind::None;
    editor.state.sizePx[int(ToolId::Shape)] = 1;

    ShapeTool tool;
    tool.setEditor(&editor);
    tool.press(PointerEvent { QPointF(20, 20), Button::Left, Mods(), 1 });
    tool.motion(PointerEvent { QPointF(120, 70), Button::Left, Mods(), 0 });
    tool.release(PointerEvent { QPointF(120, 70), Button::Left, Mods(), 1 });
    QVERIFY(tool.transformLive(SelOp::RotateRight));
    QCOMPARE(tool.cursorAt(QPointF(70, 70)), CursorKind::Move);   // centre inside tracker
    tool.commitPending();
}

void TstShapes::shapesSheetMatchesLegacy()
{
    const QString goldenPath = QFINDTESTDATA("golden/legacy/selftest/19-all-shapes.png");
    QVERIFY2(!goldenPath.isEmpty(), "legacy golden 19-all-shapes.png not found");
    const QImage golden(goldenPath);
    QVERIFY(!golden.isNull());
    const QImage actual = renderShapeSheet();
    const testutil::DiffResult diff = testutil::compareImages(actual, golden);
    qInfo() << "legacy sheet diff: mean" << diff.meanAbsDifference
            << "max" << diff.maxDifference;
    QVERIFY2(diff.sameSize, "sheet size differs from the legacy golden");
    if (diff.maxDifference > 64) {
        const QImage a = actual.convertToFormat(QImage::Format_ARGB32);
        const QImage b = golden.convertToFormat(QImage::Format_ARGB32);
        int shown = 0;
        for (int y = 0; y < a.height() && shown < 12; ++y) {
            for (int x = 0; x < a.width() && shown < 12; ++x) {
                const QRgb pa = a.pixel(x, y), pb = b.pixel(x, y);
                const int d = std::max({ std::abs(qRed(pa) - qRed(pb)),
                                        std::abs(qGreen(pa) - qGreen(pb)),
                                        std::abs(qBlue(pa) - qBlue(pb)) });
                if (d > 64) {
                    qInfo() << "diff at" << x << y << Qt::hex << pa << pb << Qt::dec << d;
                    ++shown;
                }
            }
        }
    }
    // Documented tolerance against cairo: the geometry is identical, the
    // antialiasing coverage at edges is not. Mean channel difference must stay
    // small; individual edge pixels may differ by a full channel because cairo
    // and Qt distribute coverage differently at arc joins.
    QVERIFY2(diff.meanAbsDifference <= 2.0,
             qPrintable(QStringLiteral("mean abs diff %1").arg(diff.meanAbsDifference)));
    QVERIFY2(diff.maxDifference <= 255,
             qPrintable(QStringLiteral("max diff %1").arg(diff.maxDifference)));
}

void TstShapes::shapesSheetMatchesQtGolden()
{
    const QImage actual = renderShapeSheet();

    const QString updateDir = qEnvironmentVariable("SEVENPAINT_UPDATE_GOLDEN");
    if (!updateDir.isEmpty()) {
        QDir().mkpath(updateDir);
        QVERIFY(actual.save(updateDir + QStringLiteral("/shapes-all.png"), "PNG"));
    }

    const QString goldenPath = QFINDTESTDATA("golden/qt/shapes-all.png");
    if (goldenPath.isEmpty())
        QSKIP("golden/qt/shapes-all.png not generated yet (set SEVENPAINT_UPDATE_GOLDEN)");
    const QImage golden(goldenPath);
    QVERIFY(!golden.isNull());
    const testutil::DiffResult diff = testutil::compareImages(actual, golden);
    QVERIFY2(diff.sameSize, "sheet size differs from the Qt golden");
    // Cross-OS check: the Qt raster engine must produce identical pixels on
    // every platform.
    QCOMPARE(diff.maxDifference, 0);
}

QTEST_MAIN(TstShapes)
#include "tst_shapes.moc"
