// Tool manager and basic tools: pencil, eraser, fill, picker, zoom.
//
// There are no legacy tool goldens in tests/golden/legacy (the GTK self-test
// only covers image ops, selection and shapes), so the expected images here
// are built from the legacy algorithms (plot_square/plot_line, flood fill)
// and compared with imagecompare.h.

#include "core/editor.h"
#include "core/imageops.h"
#include "core/tools/toolmanager.h"
#include "core/types.h"

#include "imagecompare.h"

#include <QSignalSpy>
#include <QtTest>

#include <memory>

using namespace lp;

namespace {

std::unique_ptr<Editor> makeEditor(int w = 32, int h = 32, Rgb fill = Rgb(1, 1, 1))
{
    auto ed = std::make_unique<Editor>();
    ed->setImage(newImage(w, h, fill));
    return ed;
}

PointerEvent pointer(double x, double y, Button button = Button::Left,
                     Mods mods = Mods(), int clickCount = 1)
{
    PointerEvent e;
    e.imagePos = QPointF(x, y);
    e.button = button;
    e.mods = mods;
    e.clickCount = clickCount;
    return e;
}

QImage expectedPixels(int w, int h, const QList<QPoint> &points, QRgb color)
{
    QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    for (const QPoint &p : points) {
        if (image.rect().contains(p))
            image.setPixel(p, color);
    }
    return image;
}

} // namespace

class TstTools : public QObject {
    Q_OBJECT

private slots:
    void sizeLists();
    void sizeStepping();
    void previousToolTracking();

    void pencilLine();
    void pencilNib();
    void pencilBresenham();
    void pencilUndo();

    void eraserLeftPaintsColour2();
    void eraserRightReplacesColour1Only();

    void fillInsideBorder();
    void fillExactMatch();

    void pickerSetsColourAndReturns();

    void zoomStepsPresets();
    void zoomHoverPreview();

    void cancelOnOtherButton();
};

void TstTools::sizeLists()
{
    auto ed = makeEditor();
    ToolManager &tm = ed->tools();

    tm.select(ToolId::Pencil);
    QCOMPARE(tm.sizeCount(), 4);
    QCOMPARE(tm.sizeValue(0), 1);
    QCOMPARE(tm.sizeValue(1), 2);
    QCOMPARE(tm.sizeValue(2), 3);
    QCOMPARE(tm.sizeValue(3), 4);

    tm.select(ToolId::Eraser);
    QCOMPARE(tm.sizeCount(), 4);
    QCOMPARE(tm.sizeValue(0), 4);
    QCOMPARE(tm.sizeValue(3), 10);

    tm.select(ToolId::Shape);
    QCOMPARE(tm.sizeValue(0), 1);
    QCOMPARE(tm.sizeValue(3), 8);

    tm.select(ToolId::Brush);
    ed->state.brushKind = BrushKind::Regular;
    QCOMPARE(tm.sizeValue(0), 1);
    QCOMPARE(tm.sizeValue(3), 8);
    ed->state.brushKind = BrushKind::Calligraphy1;
    QCOMPARE(tm.sizeValue(0), 3);
    QCOMPARE(tm.sizeValue(3), 10);
    ed->state.brushKind = BrushKind::Airbrush;
    QCOMPARE(tm.sizeValue(0), 4);
    QCOMPARE(tm.sizeValue(3), 24);
    ed->state.brushKind = BrushKind::NaturalPencil;
    QCOMPARE(tm.sizeValue(0), 4);
    QCOMPARE(tm.sizeValue(3), 10);
    ed->state.brushKind = BrushKind::Oil;
    QCOMPARE(tm.sizeValue(0), 8);
    QCOMPARE(tm.sizeValue(3), 40);

    tm.select(ToolId::Fill);
    QCOMPARE(tm.sizeCount(), 0);
    QVERIFY(!tm.hasSize());
    tm.select(ToolId::Picker);
    QVERIFY(!tm.hasSize());
    tm.select(ToolId::Zoom);
    QVERIFY(!tm.hasSize());
}

void TstTools::sizeStepping()
{
    auto ed = makeEditor();
    ToolManager &tm = ed->tools();

    tm.select(ToolId::Pencil);
    tm.setSize(1);
    tm.sizeStep(1);
    QCOMPARE(tm.currentSize(), 2);
    tm.sizeStep(-1);
    QCOMPARE(tm.currentSize(), 1);
    tm.sizeStep(-1);
    QCOMPARE(tm.currentSize(), 1);   // clamped at 1
    tm.setSize(50);
    tm.sizeStep(1);
    QCOMPARE(tm.currentSize(), 50);  // clamped at 50
    tm.sizeStep(-1);
    QCOMPARE(tm.currentSize(), 49);
    tm.setSize(99);
    QCOMPARE(tm.currentSize(), 50);  // setSize clamps too

    // Brush sizes live in ToolState::brushSizePx, not sizePx.
    tm.select(ToolId::Brush);
    ed->state.brushKind = BrushKind::Regular;
    ed->state.brushSizePx[int(BrushKind::Regular)] = 3;
    ed->state.sizePx[int(ToolId::Brush)] = 7;
    QCOMPARE(tm.currentSize(), 3);
    tm.sizeStep(1);
    QCOMPARE(tm.currentSize(), 4);
    QCOMPARE(ed->state.brushSizePx[int(BrushKind::Regular)], 4);
    QCOMPARE(ed->state.sizePx[int(ToolId::Brush)], 7);

    // Tools without a size list ignore Ctrl +/-.
    tm.select(ToolId::Fill);
    const int before = ed->state.sizePx[int(ToolId::Fill)];
    tm.sizeStep(1);
    QCOMPARE(ed->state.sizePx[int(ToolId::Fill)], before);
}

void TstTools::previousToolTracking()
{
    auto ed = makeEditor();
    ToolManager &tm = ed->tools();

    tm.select(ToolId::Pencil);
    tm.select(ToolId::Fill);
    QCOMPARE(ed->state.previousTool, ToolId::Pencil);

    // Switching to the picker remembers where we came from.
    tm.select(ToolId::Picker);
    QCOMPARE(ed->state.previousTool, ToolId::Fill);

    // Switching away from the picker keeps that remembered tool.
    tm.select(ToolId::Eraser);
    QCOMPARE(ed->state.previousTool, ToolId::Fill);

    tm.select(ToolId::Picker);
    QCOMPARE(ed->state.previousTool, ToolId::Eraser);
    tm.select(ToolId::Pencil);
    QCOMPARE(ed->state.previousTool, ToolId::Eraser);
}

void TstTools::pencilLine()
{
    auto ed = makeEditor(16, 16);
    ed->state.color1 = Rgb(0, 0, 0);

    ed->toolPress(pointer(2.5, 5.5));
    ed->toolMotion(pointer(7.5, 5.5));
    ed->toolRelease(pointer(7.5, 5.5));

    QList<QPoint> pts;
    for (int x = 2; x <= 7; ++x)
        pts.append(QPoint(x, 5));
    const testutil::DiffResult diff = testutil::compareImages(
        ed->document.image, expectedPixels(16, 16, pts, qRgb(0, 0, 0)));
    QVERIFY(diff.sameSize);
    QCOMPARE(diff.maxDifference, 0);
    QCOMPARE(ed->undoStack.undoCount(), 1);
}

void TstTools::pencilNib()
{
    auto ed = makeEditor(16, 16);
    ed->tools().select(ToolId::Pencil);
    ed->tools().setSize(3);
    ed->state.color1 = Rgb(0, 0, 0);

    ed->toolPress(pointer(5.5, 5.5));
    ed->toolRelease(pointer(5.5, 5.5));

    // x0 = 5 - (3-1)/2 = 4, so the nib covers 4..6.
    for (int y = 4; y <= 6; ++y)
        for (int x = 4; x <= 6; ++x)
            QCOMPARE(ed->document.image.pixel(x, y), qRgb(0, 0, 0));
    QCOMPARE(ed->document.image.pixel(3, 5), qRgb(255, 255, 255));
    QCOMPARE(ed->document.image.pixel(7, 5), qRgb(255, 255, 255));
}

void TstTools::pencilBresenham()
{
    auto ed = makeEditor(16, 16);
    ed->state.color1 = Rgb(0, 0, 0);

    ed->toolPress(pointer(0.5, 0.5));
    ed->toolMotion(pointer(4.5, 2.5));
    ed->toolRelease(pointer(4.5, 2.5));

    // Legacy integer Bresenham, e = dx + dy, both error tests per step.
    const QList<QPoint> expected { QPoint(0, 0), QPoint(1, 1), QPoint(2, 1),
                                   QPoint(3, 2), QPoint(4, 2) };
    int black = 0;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
            if (ed->document.image.pixel(x, y) == qRgb(0, 0, 0))
                ++black;
    QCOMPARE(black, expected.size());
    for (const QPoint &p : expected)
        QCOMPARE(ed->document.image.pixel(p), qRgb(0, 0, 0));
}

void TstTools::pencilUndo()
{
    auto ed = makeEditor(8, 8);
    ed->state.color1 = Rgb(0, 0, 0);
    ed->toolPress(pointer(1.5, 1.5));
    ed->toolMotion(pointer(6.5, 1.5));
    ed->toolRelease(pointer(6.5, 1.5));
    QCOMPARE(ed->undoStack.undoCount(), 1);

    ed->undo();
    QCOMPARE(ed->undoStack.undoCount(), 0);
    QCOMPARE(ed->undoStack.redoCount(), 1);
    for (int x = 0; x < 8; ++x)
        QCOMPARE(ed->document.image.pixel(x, 1), qRgb(255, 255, 255));

    ed->redo();
    QCOMPARE(ed->document.image.pixel(3, 1), qRgb(0, 0, 0));
}

void TstTools::eraserLeftPaintsColour2()
{
    auto ed = makeEditor(16, 16);
    ed->tools().select(ToolId::Eraser);
    ed->tools().setSize(1);
    ed->state.color1 = Rgb(1, 0, 0);
    ed->state.color2 = Rgb(0, 0, 1);
    ed->document.image.setPixel(5, 5, qRgb(0, 255, 0));

    ed->toolPress(pointer(5.5, 5.5));
    ed->toolRelease(pointer(5.5, 5.5));

    QCOMPARE(ed->document.image.pixel(5, 5), qRgb(0, 0, 255));
}

void TstTools::eraserRightReplacesColour1Only()
{
    auto ed = makeEditor(16, 16);
    ed->tools().select(ToolId::Eraser);
    ed->tools().setSize(1);
    ed->state.color1 = Rgb(1, 0, 0);
    ed->state.color2 = Rgb(0, 0, 1);
    for (int x = 2; x <= 4; ++x)
        ed->document.image.setPixel(x, 5, qRgb(255, 0, 0));
    for (int x = 6; x <= 8; ++x)
        ed->document.image.setPixel(x, 5, qRgb(0, 255, 0));

    ed->toolPress(pointer(2.5, 5.5, Button::Right));
    ed->toolMotion(pointer(8.5, 5.5, Button::Right));
    ed->toolRelease(pointer(8.5, 5.5, Button::Right));

    for (int x = 2; x <= 4; ++x)
        QCOMPARE(ed->document.image.pixel(x, 5), qRgb(0, 0, 255));
    for (int x = 6; x <= 8; ++x)
        QCOMPARE(ed->document.image.pixel(x, 5), qRgb(0, 255, 0));
}

void TstTools::fillInsideBorder()
{
    auto ed = makeEditor(12, 12);
    QImage &image = ed->document.image;
    for (int i = 3; i <= 9; ++i) {
        image.setPixel(i, 3, qRgb(0, 0, 0));
        image.setPixel(i, 9, qRgb(0, 0, 0));
        image.setPixel(3, i, qRgb(0, 0, 0));
        image.setPixel(9, i, qRgb(0, 0, 0));
    }
    ed->tools().select(ToolId::Fill);
    ed->state.color1 = Rgb(1, 0, 0);

    ed->toolPress(pointer(6.5, 6.5));
    ed->toolRelease(pointer(6.5, 6.5));

    QCOMPARE(image.pixel(4, 4), qRgb(255, 0, 0));
    QCOMPARE(image.pixel(8, 8), qRgb(255, 0, 0));
    QCOMPARE(image.pixel(5, 8), qRgb(255, 0, 0));
    QCOMPARE(image.pixel(3, 5), qRgb(0, 0, 0));
    QCOMPARE(image.pixel(2, 5), qRgb(255, 255, 255));
    QCOMPARE(image.pixel(10, 5), qRgb(255, 255, 255));
    QCOMPARE(ed->undoStack.undoCount(), 1);
}

void TstTools::fillExactMatch()
{
    auto ed = makeEditor(10, 4);
    QImage &image = ed->document.image;
    for (int x = 0; x < 10; ++x)
        image.setPixel(x, 1, qRgb(254, 255, 255));  // off by one: must not match
    for (int x = 0; x < 10; ++x)
        image.setPixel(x, 2, qRgb(0, 0, 0));
    ed->tools().select(ToolId::Fill);
    ed->state.color1 = Rgb(1, 0, 0);

    ed->toolPress(pointer(5.5, 0.5));
    ed->toolRelease(pointer(5.5, 0.5));

    for (int x = 0; x < 10; ++x) {
        QCOMPARE(image.pixel(x, 0), qRgb(255, 0, 0));
        QCOMPARE(image.pixel(x, 1), qRgb(254, 255, 255));
        QCOMPARE(image.pixel(x, 2), qRgb(0, 0, 0));
        QCOMPARE(image.pixel(x, 3), qRgb(255, 255, 255));
    }
}

void TstTools::pickerSetsColourAndReturns()
{
    auto ed = makeEditor(8, 8);
    ed->document.image.setPixel(3, 3, qRgb(10, 20, 30));
    ed->tools().select(ToolId::Picker);

    ed->toolPress(pointer(3.5, 3.5));
    ed->toolRelease(pointer(3.5, 3.5));

    QCOMPARE(qRound(ed->state.color1.r * 255), 10);
    QCOMPARE(qRound(ed->state.color1.g * 255), 20);
    QCOMPARE(qRound(ed->state.color1.b * 255), 30);
    QCOMPARE(ed->tools().current(), ToolId::Pencil);

    // Right button picks colour 2.
    ed->document.image.setPixel(4, 4, qRgb(200, 100, 50));
    ed->tools().select(ToolId::Picker);
    ed->toolPress(pointer(4.5, 4.5, Button::Right));
    ed->toolRelease(pointer(4.5, 4.5, Button::Right));
    QCOMPARE(qRound(ed->state.color2.r * 255), 200);
    QCOMPARE(qRound(ed->state.color2.g * 255), 100);
    QCOMPARE(qRound(ed->state.color2.b * 255), 50);
}

void TstTools::zoomStepsPresets()
{
    auto ed = makeEditor(100, 100);
    ed->tools().select(ToolId::Zoom);
    ed->state.zoom = 1.0;
    QSignalSpy spy(ed.get(), &Editor::zoomRequested);

    ed->toolPress(pointer(10.5, 20.5));
    ed->toolRelease(pointer(10.5, 20.5));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toDouble(), 2.0);
    QCOMPARE(spy.at(0).at(1).toPointF(), QPointF(10.5, 20.5));

    // Right button zooms out to the previous preset.
    ed->toolPress(pointer(10.5, 20.5, Button::Right));
    ed->toolRelease(pointer(10.5, 20.5, Button::Right));
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(1).at(0).toDouble(), 1.0);

    // Clamped at both ends.
    ed->state.zoom = 8.0;
    ed->toolPress(pointer(1.5, 1.5));
    ed->toolRelease(pointer(1.5, 1.5));
    QCOMPARE(spy.count(), 2);
    ed->state.zoom = 0.125;
    ed->toolPress(pointer(1.5, 1.5, Button::Right));
    ed->toolRelease(pointer(1.5, 1.5, Button::Right));
    QCOMPARE(spy.count(), 2);
}

void TstTools::zoomHoverPreview()
{
    auto ed = makeEditor(200, 200);
    ed->tools().select(ToolId::Zoom);
    ed->state.zoom = 1.0;
    ed->view.viewportSize = QSize(100, 100);
    ed->view.transform.zoom = 1.0;
    ed->view.transform.origin = QPointF(0, 0);

    ed->toolMotion(pointer(100.5, 100.5));

    QImage canvas(200, 200, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::white);
    {
        QPainter painter(&canvas);
        ed->tools().drawOverlay(painter, ed->view.transform);
    }
    // Next preset is 2x, so the preview is 50x50 around the hover point,
    // clamped to 75..125. Its outline is drawn with Difference: white -> black.
    QVERIFY(canvas.pixel(75, 100) != qRgb(255, 255, 255));
    QCOMPARE(canvas.pixel(100, 100), qRgb(255, 255, 255));
}

void TstTools::cancelOnOtherButton()
{
    auto ed = makeEditor(16, 16);
    ed->state.color1 = Rgb(0, 0, 0);
    ed->toolPress(pointer(2.5, 2.5));
    ed->toolMotion(pointer(10.5, 10.5));
    QCOMPARE(ed->undoStack.undoCount(), 0);
    QVERIFY(ed->undoStack.hasPending());

    // The other button mid-drag cancels and restores the image.
    ed->toolPress(pointer(10.5, 10.5, Button::Right));
    QCOMPARE(ed->undoStack.undoCount(), 0);
    QVERIFY(!ed->undoStack.hasPending());
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
            QCOMPARE(ed->document.image.pixel(x, y), qRgb(255, 255, 255));
}

QTEST_MAIN(TstTools)
#include "tst_tools.moc"
