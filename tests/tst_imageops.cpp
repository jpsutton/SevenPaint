// Image operations and undo history against the legacy self-test goldens.
//
// The goldens under tests/golden/legacy/selftest come from the GTK build.
// Pure operations (rotate, flip, invert, crop, canvas grow, undo/redo) are
// compared exactly. Selection-dependent steps (01-03) are skipped because the
// selection module owns those code paths; smooth stretch/skew is compared with
// a tolerance because cairo's FILTER_GOOD and Qt's smooth scaler differ.
#include "core/imageops.h"
#include "core/palette.h"
#include "core/undo.h"
#include "imagecompare.h"

#include <QtTest>
#include <QPainter>

using namespace lp;

namespace {

QString findGolden(const QString &name)
{
    return QTest::qFindTestData(name, __FILE__, __LINE__);
}

QImage loadGolden(const QString &name)
{
    const QImage image(findGolden(name));
    return image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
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

} // namespace

class TstImageOps : public QObject {
    Q_OBJECT
private slots:
    void rgbPxConversion();
    void rotateMatchesGolden();
    void rotateFourIsIdentity();
    void flipMatchesGolden();
    void invertMatchesGolden();
    void cropMatchesGolden();
    void canvasGrowMatchesGolden();
    void stretchSkewIdentityIsExact();
    void stretchSkewMatchesGoldenWithinTolerance();
    void monochromeThreshold();
    void undoRedoRestoresGolden();
    void undoDiffRectangle();
    void undoRingKeepsFiftyLevelsAndRedoInvalidates();
    void paletteCustomColors();
    void selectionGoldensSkipped();
};

void TstImageOps::rgbPxConversion()
{
    // Fully transparent becomes white; opaque stays as stored.
    QCOMPARE(pxToRgb(0x00000000u), Rgb(1, 1, 1));
    QCOMPARE(rgbToPx(Rgb(0, 0, 0)), 0xFF000000u);
    QCOMPARE(rgbToPx(Rgb(1, 1, 1)), 0xFFFFFFFFu);
    // Premultiplied input is un-premultiplied when alpha != 255.
    const Rgb half = pxToRgb(0x80FF0000u);
    QCOMPARE(half.r, 255.0 * 255 / 128 / 255.0);
    QCOMPARE(half.g, 0.0);
    QCOMPARE(half.b, 0.0);
}

void TstImageOps::rotateMatchesGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/08-rot-right.png"));
    QVERIFY(!base.isNull());
    QVERIFY(!golden.isNull());
    expectExact(rotateImage(base, 1), golden, "rotate 90 right");
    // Undoing that rotation is the pattern again (09-undo-rot).
    const QImage undoGolden = loadGolden(QStringLiteral("golden/legacy/selftest/09-undo-rot.png"));
    expectExact(rotateImage(golden, 3), undoGolden, "rotate 90 left");
}

void TstImageOps::rotateFourIsIdentity()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    QVERIFY(!base.isNull());
    expectExact(rotateImage(base, 4), base, "rotate 4 quarter turns");
}

void TstImageOps::flipMatchesGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage flipH = loadGolden(QStringLiteral("golden/legacy/selftest/04-flip-h.png"));
    const QImage flipV = loadGolden(QStringLiteral("golden/legacy/selftest/05-flip-v.png"));
    QVERIFY(!base.isNull());
    expectExact(flipImage(base, true), flipH, "flip horizontal");
    expectExact(flipImage(flipH, false), flipV, "flip vertical");
}

void TstImageOps::invertMatchesGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/07-invert.png"));
    QVERIFY(!base.isNull());
    QImage inverted = base;
    invertImage(inverted);
    expectExact(inverted, golden, "invert");
}

void TstImageOps::cropMatchesGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/12-crop.png"));
    QVERIFY(!base.isNull());
    // The crop selection is (120, 20, 80, 80); the rest takes colour 2 (white).
    expectExact(cropImage(base, QRect(120, 20, 80, 80), Rgb(1, 1, 1)), golden, "crop");
}

void TstImageOps::canvasGrowMatchesGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/14-canvas-grow.png"));
    QVERIFY(!base.isNull());
    QCOMPARE(golden.size(), QSize(300, 200));
    expectExact(resizeCanvasImage(base, 300, 200, Rgb(1, 1, 1)), golden, "canvas grow");
}

void TstImageOps::stretchSkewIdentityIsExact()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    QVERIFY(!base.isNull());
    expectExact(stretchSkewImage(base, base.width(), base.height(), 0, 0,
                                Rgb(1, 1, 1), false),
               base, "stretch/skew identity");
}

void TstImageOps::stretchSkewMatchesGoldenWithinTolerance()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/11-resize-skew-v.png"));
    QVERIFY(!base.isNull());
    const QImage out = stretchSkewImage(base, 360, 160, 0, 15, Rgb(1, 1, 1), false);
    QCOMPARE(out.size(), golden.size());
    const testutil::DiffResult diff = testutil::compareImages(out, golden);
    QVERIFY(diff.sameSize);
    // cairo FILTER_GOOD vs Qt's smooth scaler: same geometry, soft edges differ.
    QVERIFY2(diff.meanAbsDifference < 0.1,
             qPrintable(QStringLiteral("mean abs difference %1").arg(diff.meanAbsDifference)));
}

void TstImageOps::monochromeThreshold()
{
    QImage image(3, 1, QImage::Format_ARGB32_Premultiplied);
    image.setPixel(0, 0, qRgb(255, 255, 255));
    image.setPixel(1, 0, qRgb(0, 0, 0));
    image.setPixel(2, 0, qRgb(128, 128, 128));  // luminance ~0.5 -> white
    monochromeImage(image);
    QCOMPARE(image.pixel(0, 0), 0xFFFFFFFFu);
    QCOMPARE(image.pixel(1, 0), 0xFF000000u);
    QCOMPARE(image.pixel(2, 0), 0xFFFFFFFFu);
}

void TstImageOps::undoRedoRestoresGolden()
{
    const QImage base = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    const QImage rotated = loadGolden(QStringLiteral("golden/legacy/selftest/08-rot-right.png"));
    QVERIFY(!base.isNull());

    UndoStack stack;
    stack.begin(base);
    QImage image = rotateImage(base, 1);
    stack.commit(image);
    QCOMPARE(stack.undoCount(), 1);

    QVERIFY(stack.undo(image));
    expectExact(image, base, "undo rotate");
    QCOMPARE(stack.redoCount(), 1);

    QVERIFY(stack.redo(image));
    expectExact(image, rotated, "redo rotate");
}

void TstImageOps::undoDiffRectangle()
{
    QImage base = newImage(20, 20, Rgb(1, 1, 1));
    QImage changed = base;
    {
        QPainter p(&changed);
        p.fillRect(QRect(5, 6, 3, 4), Qt::red);
    }

    UndoStack stack;
    stack.begin(base);
    stack.commit(changed);

    QImage image = changed;
    QVERIFY(stack.undo(image));
    expectExact(image, base, "undo diff rect");
    QVERIFY(stack.redo(image));
    expectExact(image, changed, "redo diff rect");
}

void TstImageOps::undoRingKeepsFiftyLevelsAndRedoInvalidates()
{
    QImage image = newImage(4, 4, Rgb(1, 1, 1));
    UndoStack stack;
    for (int i = 0; i < UndoLevels + 5; ++i) {
        QImage next = image;
        next.setPixel(i % 4, i / 4 % 4, qRgb(i, 0, 0));
        stack.pushFull(image, next);
        image = next;
    }
    QCOMPARE(stack.undoCount(), UndoLevels);

    QVERIFY(stack.undo(image));
    QCOMPARE(stack.redoCount(), 1);
    // A new step drops the redo history.
    stack.pushFull(image, newImage(2, 2, Rgb(0, 0, 0)));
    QCOMPARE(stack.redoCount(), 0);
}

void TstImageOps::paletteCustomColors()
{
    Rgb colors[NCustomColors] = {};
    int count = 0;
    addCustomColor(colors, count, Rgb(1, 0, 0));
    addCustomColor(colors, count, Rgb(0, 1, 0));
    // Duplicates (within 1e-3) do not move or grow.
    addCustomColor(colors, count, Rgb(1, 0, 0));
    QCOMPARE(count, 2);
    QCOMPARE(colors[0], Rgb(1, 0, 0));
    QCOMPARE(colors[1], Rgb(0, 1, 0));

    for (int i = 2; i < NCustomColors; ++i)
        addCustomColor(colors, count, Rgb(i / 10.0, 0, 0));
    QCOMPARE(count, NCustomColors);
    // The oldest slot is replaced.
    addCustomColor(colors, count, Rgb(0, 0, 1));
    QCOMPARE(count, NCustomColors);
    QCOMPARE(colors[0], Rgb(0, 1, 0));
    QCOMPARE(colors[NCustomColors - 1], Rgb(0, 0, 1));
}

void TstImageOps::selectionGoldensSkipped()
{
    // 01-sel-rot90, 02-undo-sel-rot and 03-sel-resize-skew go through
    // Selection (floating pixels, mask, lift/stamp), which is the selection
    // module's code path. The non-selection parts of those steps are covered
    // by rotateMatchesGolden and undoRedoRestoresGolden.
    QSKIP("selection-dependent goldens belong to the selection module");
}

QTEST_MAIN(TstImageOps)
#include "tst_imageops.moc"
