// Selection model and the rectangular / free-form select tools.
//
// Rectangular selections are compared exactly. Free-form masks come from
// Qt's aliased rasteriser instead of the legacy renderer's, so the boundary
// may differ by one pixel: mask tests require the same bounding box and a mask
// area within a documented tolerance, and the legacy self-test goldens are
// compared with a mean-absolute-difference tolerance (interior must match,
// edges may not).
#include "core/editor.h"
#include "core/imageops.h"
#include "core/selection.h"
#include "core/tools/selecttool.h"
#include "imagecompare.h"

#include <QtTest>

using namespace lp;

namespace {

QString findGolden(const QString &name)
{
    return QTest::qFindTestData(name, __FILE__, __LINE__);
}

QImage loadGolden(const QString &name)
{
    QImage image(findGolden(name));
    return image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

void loadPattern(Editor &ed)
{
    ed.setImage(loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png")));
}

PointerEvent pointer(QPointF pos, Button button = Button::Left, Mods mods = {},
                     int clickCount = 1)
{
    PointerEvent e;
    e.imagePos = pos;
    e.button = button;
    e.mods = mods;
    e.clickCount = clickCount;
    return e;
}

void expectExact(const QImage &actual, const QImage &expected, const char *what)
{
    const testutil::DiffResult diff = testutil::compareImages(actual, expected);
    QVERIFY2(diff.sameSize,
             qPrintable(QStringLiteral("%1: size %2x%3 != %4x%5")
                            .arg(QString::fromLatin1(what))
                            .arg(actual.width()).arg(actual.height())
                            .arg(expected.width()).arg(expected.height())));
    QVERIFY2(diff.maxDifference == 0,
             qPrintable(QStringLiteral("%1: pixels differ (max %2, mean %3)")
                            .arg(QString::fromLatin1(what))
                            .arg(diff.maxDifference)
                            .arg(diff.meanAbsDifference)));
}

// Free-form boundaries are rasterised differently by Qt and the legacy
// renderer. Require
// the same size and a small mean difference; large interior errors still fail.
void expectTolerant(const QImage &actual, const QImage &expected, double maxMean,
                    const char *what)
{
    const testutil::DiffResult diff = testutil::compareImages(actual, expected);
    QVERIFY2(diff.sameSize,
             qPrintable(QStringLiteral("%1: size %2x%3 != %4x%5")
                            .arg(QString::fromLatin1(what))
                            .arg(actual.width()).arg(actual.height())
                            .arg(expected.width()).arg(expected.height())));
    QVERIFY2(diff.meanAbsDifference <= maxMean,
             qPrintable(QStringLiteral("%1: mean difference %2 > %3 (max %4)")
                            .arg(QString::fromLatin1(what))
                            .arg(diff.meanAbsDifference).arg(maxMean)
                            .arg(diff.maxDifference)));
}

void freeform(SelectTool &tool, const QVector<QPointF> &points)
{
    tool.press(pointer(points.first()));
    for (int i = 1; i < points.size(); ++i)
        tool.motion(pointer(points[i], Button::Left));
    tool.release(pointer(points.first()));
}

QVector<QPointF> selftestLasso()
{
    return { { 20, 20 }, { 110, 15 }, { 110, 80 }, { 60, 100 }, { 15, 70 }, { 20, 20 } };
}

double polygonArea(const QVector<QPointF> &points)
{
    double twice = 0;
    for (int i = 0; i < points.size(); ++i) {
        const QPointF &a = points[i];
        const QPointF &b = points[(i + 1) % points.size()];
        twice += a.x() * b.y() - b.x() * a.y();
    }
    return std::fabs(twice) / 2;
}

int maskCount(const QImage &mask)
{
    int count = 0;
    for (int y = 0; y < mask.height(); ++y) {
        const uchar *line = mask.constScanLine(y);
        for (int x = 0; x < mask.width(); ++x)
            if (line[x])
                ++count;
    }
    return count;
}

} // namespace

class TstSelection : public QObject {
    Q_OBJECT
private slots:
    void rectSelectionExact();
    void handlesResize();
    void ctrlCopyLeavesOriginal();
    void shiftSmearStampsCopies();
    void arrowNudge();
    void invertSelection();
    void deleteSelectionAndUndo();
    void pasteGrowsCanvas();
    void getPixelsCompositedOnWhite();
    void lassoMaskBoundsAndAreaTolerance();
    void legacyFreeformTransparentMoveGolden();
    void legacyDeleteUndoPasteGoldens();
};

void TstSelection::rectSelectionExact()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 110, 80 }));
    tool.release(pointer({ 110, 80 }));

    QVERIFY(ed.selection.active);
    QVERIFY(!ed.selection.floating);
    QVERIFY(ed.selection.mask.isNull());
    QCOMPARE(ed.selection.rect, QRect(10, 10, 100, 70));
}

void TstSelection::handlesResize()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 110, 80 }));
    tool.release(pointer({ 110, 80 }));

    // Handle 4 is the bottom-right corner.
    tool.press(pointer({ 110, 80 }));
    QCOMPARE(tool.cursorAt({ 110, 80 }), CursorKind::ResizeNWSE);
    tool.motion(pointer({ 120, 90 }));
    tool.release(pointer({ 120, 90 }));
    QCOMPARE(ed.selection.rect, QRect(10, 10, 110, 80));
}

void TstSelection::ctrlCopyLeavesOriginal()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 110, 80 }));
    tool.release(pointer({ 110, 80 }));
    const QImage before = ed.document.image.copy();

    tool.press(pointer({ 50, 50 }, Button::Left, Mods(Mod::Control)));
    tool.motion(pointer({ 60, 50 }));
    tool.release(pointer({ 60, 50 }));
    tool.commitPending();

    // The source area was copied, not cut.
    QCOMPARE(ed.document.image.pixel(50, 50), before.pixel(50, 50));
    QCOMPARE(ed.document.image.pixel(60, 50), before.pixel(50, 50));
}

void TstSelection::shiftSmearStampsCopies()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 110, 80 }));
    tool.release(pointer({ 110, 80 }));
    const QImage before = ed.document.image.copy();

    tool.press(pointer({ 50, 50 }));
    tool.motion(pointer({ 55, 50 }, Button::Left, Mods(Mod::Shift)));
    tool.motion(pointer({ 60, 50 }, Button::Left, Mods(Mod::Shift)));
    tool.release(pointer({ 60, 50 }));
    tool.commitPending();

    // Every smear step stamped a copy, so the original spot is painted back.
    QCOMPARE(ed.document.image.pixel(50, 50), before.pixel(50, 50));
    QCOMPARE(ed.document.image.pixel(60, 50), before.pixel(50, 50));
}

void TstSelection::arrowNudge()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 110, 80 }));
    tool.release(pointer({ 110, 80 }));

    KeyEvent right;
    right.key = Key::Right;
    for (int i = 0; i < 3; ++i)
        QVERIFY(tool.key(right));
    QCOMPARE(ed.selection.rect, QRect(13, 10, 100, 70));
    QVERIFY(ed.selection.floating);

    KeyEvent ctrlRight = right;
    ctrlRight.mods = Mods(Mod::Control);
    QVERIFY(!tool.key(ctrlRight));
    QCOMPARE(ed.selection.rect, QRect(13, 10, 100, 70));
}

void TstSelection::invertSelection()
{
    Editor ed;
    ed.setImage(newImage(40, 30, Rgb(1, 1, 1)));
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 5, 5 }));
    tool.motion(pointer({ 15, 15 }));
    tool.release(pointer({ 15, 15 }));

    selInvert(ed);
    QCOMPARE(ed.selection.rect, QRect(0, 0, 40, 30));
    QCOMPARE(ed.selection.mask.format(), QImage::Format_Alpha8);
    QCOMPARE(int(ed.selection.mask.constScanLine(10)[10]), 0);
    QCOMPARE(int(ed.selection.mask.constScanLine(0)[0]), 255);
}

void TstSelection::deleteSelectionAndUndo()
{
    Editor ed;
    loadPattern(ed);
    const QImage before = ed.document.image.copy();
    SelectTool tool(SelectTool::Kind::Rect);
    tool.setEditor(&ed);
    tool.press(pointer({ 10, 10 }));
    tool.motion(pointer({ 15, 15 }));
    tool.release(pointer({ 15, 15 }));

    selDelete(ed);
    QVERIFY(!ed.selection.active);
    QCOMPARE(ed.document.image.pixel(12, 12), qRgb(255, 255, 255));

    ed.undo();
    expectExact(ed.document.image, before, "undo delete");
}

void TstSelection::pasteGrowsCanvas()
{
    Editor ed;
    ed.setImage(newImage(240, 160, Rgb(1, 1, 1)));
    const QImage pasted = newImage(300, 60, Rgb(0.2, 0.4, 0.9));
    selFromImage(ed, pasted, 0, 0);

    QCOMPARE(ed.document.image.size(), QSize(300, 160));
    QVERIFY(ed.selection.active);
    QVERIFY(ed.selection.floating);
    QVERIFY(ed.selection.fromPaste);
    QCOMPARE(ed.selection.rect, QRect(0, 0, 300, 60));
    QCOMPARE(ed.selection.pixels.size(), QSize(300, 60));
    // The grown strip takes colour 2.
    QCOMPARE(ed.document.image.pixel(250, 100), qRgb(255, 255, 255));
}

void TstSelection::getPixelsCompositedOnWhite()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Free);
    tool.setEditor(&ed);
    freeform(tool, selftestLasso());

    const QImage pixels = selGetPixels(ed);
    QCOMPARE(pixels.format(), QImage::Format_ARGB32_Premultiplied);
    QCOMPARE(pixels.size(), ed.selection.rect.size());
    // Inside the lasso is the canvas; outside the mask is white, not transparent.
    const QPoint inside = QPoint(60, 50) - ed.selection.rect.topLeft();
    const QPoint outside = QPoint(105, 20) - ed.selection.rect.topLeft();
    QCOMPARE(pixels.pixel(inside), ed.document.image.pixel(60, 50));
    QCOMPARE(pixels.pixel(outside), qRgb(255, 255, 255));
}

void TstSelection::lassoMaskBoundsAndAreaTolerance()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Free);
    tool.setEditor(&ed);
    const QVector<QPointF> points = selftestLasso();
    freeform(tool, points);

    QVERIFY(ed.selection.active);
    QCOMPARE(ed.selection.mask.format(), QImage::Format_Alpha8);
    QCOMPARE(ed.selection.rect, QRect(15, 15, 96, 86));
    QCOMPARE(int(ed.selection.mask.constScanLine(50 - 15)[60 - 15]), 255);
    QCOMPARE(int(ed.selection.mask.constScanLine(0)[0]), 0);

    // Documented tolerance: the aliased legacy and Qt rasterisers may disagree
    // on the boundary ring, so allow 5% of the analytic polygon area.
    const double area = polygonArea(points);
    const int count = maskCount(ed.selection.mask);
    QVERIFY2(std::fabs(count - area) <= area * 0.05,
             qPrintable(QStringLiteral("mask area %1 vs polygon %2").arg(count).arg(area)));
}

void TstSelection::legacyFreeformTransparentMoveGolden()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Free);
    tool.setEditor(&ed);
    freeform(tool, selftestLasso());
    ed.state.transparentSelection = true;

    KeyEvent right;
    right.key = Key::Right;
    for (int i = 0; i < 30; ++i)
        QVERIFY(tool.key(right));
    tool.commitPending();

    // Boundary pixels may differ; the interior must match.
    expectTolerant(ed.document.image,
                   loadGolden(QStringLiteral("golden/legacy/selftest/15-freeform-moved.png")),
                   1.0, "freeform moved");
}

void TstSelection::legacyDeleteUndoPasteGoldens()
{
    Editor ed;
    loadPattern(ed);
    SelectTool tool(SelectTool::Kind::Free);
    tool.setEditor(&ed);
    freeform(tool, selftestLasso());
    KeyEvent right;
    right.key = Key::Right;
    for (int i = 0; i < 30; ++i)
        tool.key(right);
    tool.commitPending();
    ed.undo();

    selSelectAll(ed);
    selDelete(ed);
    expectExact(ed.document.image,
                loadGolden(QStringLiteral("golden/legacy/selftest/16-deleted.png")),
                "deleted");

    ed.undo();
    expectExact(ed.document.image,
                loadGolden(QStringLiteral("golden/legacy/selftest/17-undo-delete.png")),
                "undo delete");

    const QImage pasted = newImage(300, 60, Rgb(0.2, 0.4, 0.9));
    selFromImage(ed, pasted, 0, 0);
    selClear(ed, true);
    expectExact(ed.document.image,
                loadGolden(QStringLiteral("golden/legacy/selftest/18-paste-grow.png")),
                "paste grow");
}

QTEST_MAIN(TstSelection)
#include "tst_selection.moc"
