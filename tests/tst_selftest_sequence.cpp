// The legacy developer self-test sequence, driven through Editor/ToolManager.
//
// Comparison policy, following the port plan:
//   * Pixel-exact operations (rotate, flip, invert, crop, set size, undo/redo,
//     paste-grow, delete) must match tests/golden/legacy/selftest exactly:
//     maxDifference == 0.
//   * Antialiased shapes, brushes and text get a documented tolerance:
//     mean-absolute-difference and maximum-difference thresholds.
//   * When a matching Qt golden exists it must match exactly as well.
//
// The operation sequence starts from 00-pattern.png, not from the Qt drawing
// of the same pattern. Qt's text and arc rasterisers differ from cairo/Pango at
// the pixel level (the pattern is checked separately below with a tolerance),
// and an exact comparison of the following steps is only meaningful when both
// implementations start from identical pixels.
#include "core/editor.h"
#include "core/imageops.h"
#include "imagecompare.h"
#include "selftest_sequence.h"

#include <QFileInfo>
#include <QPainter>
#include <QTemporaryDir>
#include <QtTest>

using namespace lp;

namespace {

QImage loadGolden(const QString &name)
{
    QImage image(QTest::qFindTestData(name, __FILE__, __LINE__));
    return image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

QString stepFile(int index, const QString &name)
{
    return QStringLiteral("%1-%2.png").arg(index, 2, 10, QLatin1Char('0')).arg(name);
}

void expectExact(const QImage &actual, const QImage &expected, const QString &what)
{
    const testutil::DiffResult diff = testutil::compareImages(actual, expected);
    QVERIFY2(diff.sameSize,
             qPrintable(QStringLiteral("%1: size %2x%3 != %4x%5").arg(what)
                            .arg(actual.width()).arg(actual.height())
                            .arg(expected.width()).arg(expected.height())));
    QVERIFY2(diff.maxDifference == 0,
             qPrintable(QStringLiteral("%1: pixels differ (max %2, mean %3)").arg(what)
                            .arg(diff.maxDifference).arg(diff.meanAbsDifference)));
}

void expectTolerant(const QImage &actual, const QImage &expected, double maxMean,
                    int maxMax, const QString &what)
{
    const testutil::DiffResult diff = testutil::compareImages(actual, expected);
    QVERIFY2(diff.sameSize,
             qPrintable(QStringLiteral("%1: size %2x%3 != %4x%5").arg(what)
                            .arg(actual.width()).arg(actual.height())
                            .arg(expected.width()).arg(expected.height())));
    QVERIFY2(diff.meanAbsDifference <= maxMean,
             qPrintable(QStringLiteral("%1: mean difference %2 > %3 (max %4)").arg(what)
                            .arg(diff.meanAbsDifference).arg(maxMean)
                            .arg(diff.maxDifference)));
    QVERIFY2(diff.maxDifference <= maxMax,
             qPrintable(QStringLiteral("%1: max difference %2 > %3").arg(what)
                            .arg(diff.maxDifference).arg(maxMax)));
}

} // namespace

class TstSelfTestSequence : public QObject {
    Q_OBJECT
private slots:
    void patternWithinTolerance();
    void operationSequence();
};

// The shapes are compared with the legacy image; the text ("Paint F" in the
// default sans font, below y = 96) is not, since what it looks like depends on
// which fonts the system has. For the text the test only checks that about as
// much ink was drawn. Qt and cairo rasterise the circle edge a little
// differently, hence the tolerance.
void TstSelfTestSequence::patternWithinTolerance()
{
    Editor ed;
    ed.setImage(newImage(240, 160, Rgb(1, 1, 1)));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QImage drawn;
    selftest::drawTestPattern(ed);
    selftest::snapshotStep(ed, dir.path(), 0, QStringLiteral("pattern"),
                           [&drawn](const selftest::SnapshotInfo &info) { drawn = info.image; });

    QVERIFY(QFileInfo::exists(dir.filePath(QStringLiteral("00-pattern.png"))));
    const QImage golden = loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png"));
    QCOMPARE(drawn.size(), golden.size());

    constexpr int textTop = 96;
    const QRect textBand(0, textTop, drawn.width(), drawn.height() - textTop);
    auto withoutText = [&textBand](QImage image) {
        QPainter(&image).fillRect(textBand, Qt::white);
        return image;
    };
    expectTolerant(withoutText(drawn), withoutText(golden), 1.0, 255, QStringLiteral("pattern shapes"));

    auto ink = [&textBand](const QImage &image) {
        int dark = 0;
        for (int y = textBand.top(); y <= textBand.bottom(); ++y)
            for (int x = textBand.left(); x <= textBand.right(); ++x)
                dark += qGray(image.pixel(x, y)) < 128;
        return dark;
    };
    const int drawnInk = ink(drawn);
    const int goldenInk = ink(golden);
    QVERIFY2(drawnInk > goldenInk / 2 && drawnInk < goldenInk * 2,
             qPrintable(QStringLiteral("pattern text: %1 dark pixels, legacy has %2")
                            .arg(drawnInk).arg(goldenInk)));
}

void TstSelfTestSequence::operationSequence()
{
    Editor ed;
    ed.setImage(loadGolden(QStringLiteral("golden/legacy/selftest/00-pattern.png")));
    ed.undoClear();

    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    int snapshots = 0;
    selftest::runOperationSequence(
        ed, dir.path(),
        [&snapshots](const selftest::SnapshotInfo &info) {
            ++snapshots;
            const QString what = stepFile(info.index, info.name);
            const QImage expected =
                loadGolden(QStringLiteral("golden/legacy/selftest/") + what);
            switch (info.index) {
            // Selection resize/skew uses the smooth filter. Observed:
            // max 58, mean 0.022.
            case 3:
                expectTolerant(info.image, expected, 0.10, 80, what);
                break;
            // Whole-image resize/skew. Observed: max 10, mean 0.035.
            case 11:
                expectTolerant(info.image, expected, 0.10, 20, what);
                break;
            // Free-form mask boundary. Observed exactly equal here, but the
            // mask comes from a different rasteriser, so keep a tolerance.
            case 15:
                expectTolerant(info.image, expected, 1.0, 255, what);
                break;
            // Shapes and media use Qt's antialiased rasteriser. Observed:
            // all-shapes max 204 mean 0.77; outline max 183 mean 3.02;
            // fill max 244 mean 3.50.
            case 19: {
                expectTolerant(info.image, expected, 1.5, 255, what);
                expectExact(info.image, loadGolden(QStringLiteral("golden/qt/shapes-all.png")),
                            what + QStringLiteral(" (Qt golden)"));
                break;
            }
            case 20:
                expectTolerant(info.image, expected, 4.0, 255, what);
                break;
            case 21:
                expectTolerant(info.image, expected, 4.5, 255, what);
                break;
            default:
                expectExact(info.image, expected, what);
                break;
            }
        });

    QCOMPARE(snapshots, 21);
    QCOMPARE(QDir(dir.path()).entryList({ QStringLiteral("*.png") }, QDir::Files).size(), 21);
}

QTEST_MAIN(TstSelfTestSequence)
#include "tst_selftest_sequence.moc"
