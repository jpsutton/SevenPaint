#include "core/brush/airbrush.h"
#include "core/brush/media.h"
#include "core/brush/textures.h"
#include "core/editor.h"
#include "core/imageops.h"
#include "core/prng.h"
#include "core/tools/brushtool.h"

#include "imagecompare.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QtTest>

using namespace lp;

namespace {

QByteArray imageHash(const QImage &image)
{
    const QImage argb = image.convertToFormat(QImage::Format_ARGB32);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (int y = 0; y < argb.height(); ++y)
        hash.addData(QByteArray(reinterpret_cast<const char *>(argb.constScanLine(y)),
                              qsizetype(argb.width()) * 4));
    return hash.result().toHex();
}

QString goldenDir()
{
    return QFileInfo(QString::fromUtf8(__FILE__)).absolutePath() + QStringLiteral("/golden/qt");
}

// Exact on the generating machine; the small tolerance keeps the check
// meaningful on other OSes where the rasteriser may round differently.
bool checkGolden(const QImage &actual, const QString &name, QString *why)
{
    const QString path = goldenDir() + QLatin1Char('/') + name;
    if (qEnvironmentVariableIsSet("LP_UPDATE_GOLDEN")) {
        QDir().mkpath(goldenDir());
        if (!actual.save(path)) {
            *why = QStringLiteral("cannot write %1").arg(path);
            return false;
        }
        return true;
    }
    const QImage expected(path);
    if (expected.isNull()) {
        *why = QStringLiteral("missing golden %1").arg(path);
        return false;
    }
    const testutil::DiffResult diff = testutil::compareImages(actual, expected);
    if (!diff.sameSize) {
        *why = QStringLiteral("%1: size %2x%3, expected %4x%5")
                   .arg(name)
                   .arg(actual.width()).arg(actual.height())
                   .arg(expected.width()).arg(expected.height());
        return false;
    }
    if (diff.meanAbsDifference > 0.02 || diff.maxDifference > 4) {
        *why = QStringLiteral("%1: mean %2 max %3")
                   .arg(name).arg(diff.meanAbsDifference).arg(diff.maxDifference);
        return false;
    }
    return true;
}

int nonWhitePixels(const QImage &image)
{
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x)
            if (qRed(line[x]) != 255 || qGreen(line[x]) != 255 || qBlue(line[x]) != 255)
                ++count;
    }
    return count;
}

QImage blankCanvas(int w = 200, int h = 120)
{
    QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    return image;
}

// A deterministic S-curve, evaluated as a quadratic Bezier so no libm is
// involved and the goldens can match on every OS.
QPointF curvePoint(double t, int w, int h)
{
    const QPointF p0(10, h * 3.0 / 4.0);
    const QPointF p1(w / 2.0, -h / 4.0);
    const QPointF p2(w - 10, h / 4.0);
    const double u = 1.0 - t;
    return p0 * (u * u) + p1 * (2 * u * t) + p2 * (t * t);
}

QPainterPath curvePath(int w, int h)
{
    QPainterPath path;
    path.moveTo(curvePoint(0, w, h));
    for (int i = 1; i <= 40; ++i)
        path.lineTo(curvePoint(i / 40.0, w, h));
    return path;
}

QImage renderBrush(BrushKind kind, int w = 200, int h = 120)
{
    QImage image = blankCanvas(w, h);
    const int size = kind == BrushKind::Airbrush ? 8
        : (kind == BrushKind::Calligraphy1 || kind == BrushKind::Calligraphy2) ? 6
        : kind == BrushKind::Regular ? 4
                                    : 8;
    const Rgb color(0.15, 0.25, 0.65);

    if (kind == BrushKind::Airbrush) {
        AirbrushState air;
        air.rng.seed(17, 3);
        air.diameter = airbrushDiameter(size);
        for (int i = 0; i <= 40; ++i) {
            air.center = curvePoint(i / 40.0, w, h);
            airbrushTick(image, air, color);
        }
        return image;
    }

    brushStrokeBegin(image, kind, color, size, curvePoint(0, w, h));
    for (int i = 1; i <= 40; ++i)
        brushStrokeTo(curvePoint(i / 40.0, w, h));
    brushStrokeEnd();
    return image;
}

QImage renderMediaStroke(MediaKind media)
{
    const int w = 200;
    const int h = 120;
    QImage image = blankCanvas(w, h);
    QPainter p(&image);
    mediaStrokePath(p, media, Rgb(0.15, 0.25, 0.65), 10, curvePath(w, h), true);
    p.end();
    return image;
}

QImage renderMediaFill(MediaKind media)
{
    const int w = 200;
    const int h = 120;
    QImage image = blankCanvas(w, h);
    QPainterPath path;
    path.addEllipse(QPointF(w / 2.0, h / 2.0), w / 3.0, h / 3.0);
    path.addRect(QRectF(20, 20, 60, 40));
    path.setFillRule(Qt::WindingFill);
    QPainter p(&image);
    mediaFillPath(p, media, Rgb(0.65, 0.2, 0.15), 10, path);
    p.end();
    return image;
}

QByteArray expectedTextureHash(MediaKind media)
{
    switch (media) {
    case MediaKind::Solid:
        return QByteArrayLiteral("b7997c60612a8f60f104b19583162aaac7dde1f1ab2e8ef7c9b935550e2b0aa8");
    case MediaKind::Crayon:
        return QByteArrayLiteral("ee0adbf940be2ba770511d104392c6a5c69c07a681de96671ae6c06f5e39b907");
    case MediaKind::Marker:
        return QByteArrayLiteral("7472cb50e65784b290c6f4c82e0394826f59e3d70d32e40513d4b89344f1bcee");
    case MediaKind::Oil:
        return QByteArrayLiteral("ee77fdc6c880199b7d7ad56cca8d8906d32c458591cf0937ab8d99d2265d113d");
    case MediaKind::NaturalPencil:
        return QByteArrayLiteral("0859304db1ad6ab74b987938c3fc7122f965f9f75233a758f3bfd6227a94ccc6");
    case MediaKind::Watercolor:
        return QByteArrayLiteral("1633430df8200f31c7708ec7b95dd9ed43ca7dab6d127744fa043e81ea326ff4");
    default:
        return {};
    }
}

QString mediaName(MediaKind media)
{
    switch (media) {
    case MediaKind::Solid: return QStringLiteral("solid");
    case MediaKind::Crayon: return QStringLiteral("crayon");
    case MediaKind::Marker: return QStringLiteral("marker");
    case MediaKind::Oil: return QStringLiteral("oil");
    case MediaKind::NaturalPencil: return QStringLiteral("natpencil");
    case MediaKind::Watercolor: return QStringLiteral("watercolor");
    default: return QStringLiteral("none");
    }
}

QString brushName(BrushKind kind)
{
    switch (kind) {
    case BrushKind::Regular: return QStringLiteral("regular");
    case BrushKind::Calligraphy1: return QStringLiteral("calligraphy1");
    case BrushKind::Calligraphy2: return QStringLiteral("calligraphy2");
    case BrushKind::Airbrush: return QStringLiteral("airbrush");
    case BrushKind::Oil: return QStringLiteral("oil");
    case BrushKind::Crayon: return QStringLiteral("crayon");
    case BrushKind::Marker: return QStringLiteral("marker");
    case BrushKind::NaturalPencil: return QStringLiteral("natpencil");
    case BrushKind::Watercolor: return QStringLiteral("watercolor");
    default: return QStringLiteral("none");
    }
}

} // namespace

class TstBrush : public QObject {
    Q_OBJECT

private slots:
    void pcgIsDeterministic()
    {
        Pcg32 a(42, 7);
        Pcg32 b(42, 7);
        for (int i = 0; i < 100; ++i)
            QCOMPARE(a.next(), b.next());
        QCOMPARE(a.range(13), b.range(13));
    }

    void valueNoiseIsDeterministic()
    {
        const QImage a = valueNoiseTexture(64, 1234);
        const QImage b = valueNoiseTexture(64, 1234);
        QCOMPARE(a.size(), QSize(64, 64));
        QCOMPARE(a.format(), QImage::Format_Alpha8);
        QCOMPARE(imageHash(a), imageHash(b));
        QVERIFY(imageHash(a) != imageHash(valueNoiseTexture(64, 1235)));
    }

    void textureHashes_data()
    {
        QTest::addColumn<int>("media");
        for (int m = int(MediaKind::Solid); m < int(MediaKind::Count); ++m)
            QTest::newRow(qPrintable(mediaName(MediaKind(m)))) << m;
    }

    void textureHashes()
    {
        QFETCH(int, media);
        const QImage a = mediaTexture(MediaKind(media));
        const QImage b = mediaTexture(MediaKind(media));
        QCOMPARE(a.size(), QSize(256, 256));
        QCOMPARE(a.format(), QImage::Format_Alpha8);
        QCOMPARE(imageHash(a), imageHash(b));
        // Pinned so a change in the PRNG or the noise maths fails here and
        // on every other platform too.
        QCOMPARE(imageHash(a), expectedTextureHash(MediaKind(media)));
    }

    void airbrushDiameterFormula()
    {
        QCOMPARE(airbrushDiameter(1), 4);
        QCOMPARE(airbrushDiameter(3), 4);
        QCOMPARE(airbrushDiameter(8), 8);
        QCOMPARE(airbrushDiameter(9), 10);
    }

    void airbrushScatterIsSeededAndInCircle()
    {
        QImage a = blankCanvas(64, 64);
        QImage b = blankCanvas(64, 64);
        AirbrushState sa;
        AirbrushState sb;
        sa.rng.seed(99, 1);
        sb.rng.seed(99, 1);
        sa.center = sb.center = QPointF(32, 32);
        sa.diameter = sb.diameter = 10;

        const QRect ra = airbrushTick(a, sa, Rgb(0, 0, 0));
        const QRect rb = airbrushTick(b, sb, Rgb(0, 0, 0));
        QCOMPARE(ra, rb);
        QVERIFY(!ra.isEmpty());
        QVERIFY(a == b);

        int painted = 0;
        for (int y = 0; y < a.height(); ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(a.constScanLine(y));
            for (int x = 0; x < a.width(); ++x) {
                if (line[x] == qRgb(255, 255, 255))
                    continue;
                ++painted;
                QCOMPARE(line[x], qRgb(0, 0, 0));
                const int dx = x - 32;
                const int dy = y - 32;
                QVERIFY(dx * dx + dy * dy <= 25);
            }
        }
        QVERIFY(painted > 0);
        QVERIFY(painted <= 10);
        QVERIFY(QRect(32 - 5, 32 - 5, 11, 11).contains(ra));
    }

    void brushPreviewsAreValid()
    {
        for (int k = 0; k < brushCount; ++k) {
            const QImage preview = brushPreview(BrushKind(k), 48, 32);
            QCOMPARE(preview.size(), QSize(48, 32));
            QCOMPARE(preview.format(), QImage::Format_ARGB32_Premultiplied);
            QVERIFY(qAlpha(preview.pixel(0, 0)) == 255);
        }
    }

    void brushStrokes_data()
    {
        QTest::addColumn<int>("kind");
        for (int k = 0; k < brushCount; ++k)
            QTest::newRow(qPrintable(brushName(BrushKind(k)))) << k;
    }

    void brushStrokes()
    {
        QFETCH(int, kind);
        const QImage actual = renderBrush(BrushKind(kind));
        QVERIFY2(nonWhitePixels(actual) > 40,
                 qPrintable(QStringLiteral("only %1 painted pixels").arg(nonWhitePixels(actual))));
        QString why;
        const bool ok = checkGolden(actual, QStringLiteral("brush-%1.png").arg(brushName(BrushKind(kind))), &why);
        QVERIFY2(ok, qPrintable(why));
    }

    void mediaStrokes_data()
    {
        QTest::addColumn<int>("media");
        for (int m = int(MediaKind::Solid); m < int(MediaKind::Count); ++m)
            QTest::newRow(qPrintable(mediaName(MediaKind(m)))) << m;
    }

    void mediaStrokes()
    {
        QFETCH(int, media);
        const QImage actual = renderMediaStroke(MediaKind(media));
        QVERIFY2(nonWhitePixels(actual) > 40,
                 qPrintable(QStringLiteral("only %1 painted pixels").arg(nonWhitePixels(actual))));
        QString why;
        const bool ok = checkGolden(actual,
                                    QStringLiteral("brush-mediastroke-%1.png").arg(mediaName(MediaKind(media))),
                                    &why);
        QVERIFY2(ok, qPrintable(why));
    }

    void mediaFills_data()
    {
        QTest::addColumn<int>("media");
        for (int m = int(MediaKind::Solid); m < int(MediaKind::Count); ++m)
            QTest::newRow(qPrintable(mediaName(MediaKind(m)))) << m;
    }

    void mediaFills()
    {
        QFETCH(int, media);
        const QImage actual = renderMediaFill(MediaKind(media));
        QVERIFY2(nonWhitePixels(actual) > 200,
                 qPrintable(QStringLiteral("only %1 painted pixels").arg(nonWhitePixels(actual))));
        QString why;
        const bool ok = checkGolden(actual,
                                    QStringLiteral("brush-mediafill-%1.png").arg(mediaName(MediaKind(media))),
                                    &why);
        QVERIFY2(ok, qPrintable(why));
    }

    void brushToolStrokesAndUndoes()
    {
        Editor editor;
        editor.setImage(newImage(80, 80, Rgb(1, 1, 1)));
        editor.state.brushKind = BrushKind::Regular;
        editor.state.brushSizePx[int(BrushKind::Regular)] = 5;
        editor.state.color1 = Rgb(0, 0, 0);

        BrushTool tool;
        tool.setEditor(&editor);
        PointerEvent e;
        e.imagePos = QPointF(20, 20);
        e.button = Button::Left;
        tool.press(e);
        e.imagePos = QPointF(50, 40);
        tool.motion(e);
        tool.release(e);

        QCOMPARE(editor.undoStack.undoCount(), 1);
        QVERIFY(editor.document.image.pixelColor(20, 20) != QColor(Qt::white));
        editor.undo();
        QCOMPARE(editor.document.image.pixelColor(20, 20), QColor(Qt::white));
    }

    void brushToolCancelRestoresImage()
    {
        Editor editor;
        editor.setImage(newImage(64, 64, Rgb(1, 1, 1)));
        editor.state.brushKind = BrushKind::Marker;
        editor.state.brushSizePx[int(BrushKind::Marker)] = 8;
        editor.state.color1 = Rgb(0, 0, 0);

        BrushTool tool;
        tool.setEditor(&editor);
        PointerEvent e;
        e.imagePos = QPointF(32, 32);
        tool.press(e);
        e.imagePos = QPointF(50, 32);
        tool.motion(e);
        tool.cancel();

        QCOMPARE(imageHash(editor.document.image), imageHash(newImage(64, 64, Rgb(1, 1, 1))));
        QCOMPARE(editor.undoStack.undoCount(), 0);
    }

    void mediaTextureNoneIsNull()
    {
        QVERIFY(mediaTexture(MediaKind::None).isNull());
        QVERIFY(!mediaTexture(MediaKind::Solid).isNull());
    }

    void translucentStrokeDoesNotBuildUp()
    {
        const QPointF a(20, 20);
        const QPointF b(60, 20);
        const auto render = [&](int passes) {
            QImage image = blankCanvas(100, 60);
            brushStrokeBegin(image, BrushKind::Marker, Rgb(0.2, 0.4, 0.6), 10, a);
            for (int i = 0; i < passes; ++i) {
                brushStrokeTo(b);
                brushStrokeTo(a);
            }
            if (passes == 0)
                brushStrokeTo(b);
            brushStrokeEnd();
            return image;
        };
        const QImage once = render(0);
        const QImage many = render(3);
        QCOMPARE(once.pixelColor(40, 20), many.pixelColor(40, 20));
        QCOMPARE(many.pixelColor(5, 5), QColor(Qt::white));
    }

    void brushToolAirbrushPress()
    {
        Editor editor;
        editor.setImage(newImage(64, 64, Rgb(1, 1, 1)));
        editor.state.brushKind = BrushKind::Airbrush;
        editor.state.brushSizePx[int(BrushKind::Airbrush)] = 8;
        editor.state.color1 = Rgb(0, 0, 0);

        BrushTool tool;
        tool.setEditor(&editor);
        PointerEvent e;
        e.imagePos = QPointF(32, 32);
        tool.press(e);

        int painted = 0;
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x)
                if (editor.document.image.pixelColor(x, y) != QColor(Qt::white))
                    ++painted;
        QVERIFY(painted > 0);
        QVERIFY(painted <= 10);

        tool.cancel();
        QCOMPARE(imageHash(editor.document.image), imageHash(newImage(64, 64, Rgb(1, 1, 1))));
    }
};

QTEST_MAIN(TstBrush)
#include "tst_brush.moc"
