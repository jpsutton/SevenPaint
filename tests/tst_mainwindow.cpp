#include "core/clipboardport.h"
#include "core/brush/media.h"
#include "core/editor.h"
#include "core/shapes/shapepath.h"
#include "core/tools/toolmanager.h"
#include "ui/canvasview.h"
#include "ui/dialogs/properties.h"
#include "ui/mainwindow.h"
#include "ui/titlebar.h"

#include <QtTest>

#include <QComboBox>
#include <QFileInfo>
#include <QLabel>
#include <QPainter>
#include <QtMath>
#include <QSpinBox>
#include <QTabBar>
#include <QTemporaryDir>

using namespace lp;

class FakeClipboard : public ClipboardPort {
public:
    void setText(const QString &text) override { m_text = text; }
    QString text() const override { return m_text; }
    void setImage(const QImage &image) override { m_image = image; }
    QImage image() const override { return m_image; }
    void setUrls(const QList<QUrl> &urls) override { m_urls = urls; }
    QList<QUrl> urls() const override { return m_urls; }

private:
    QString m_text;
    QImage m_image;
    QList<QUrl> m_urls;
};

// The picture in the README screenshots, drawn with SevenPaint's own brushes
// and shapes: a house on a hill on a summer day.
QImage docsArtwork()
{
    QImage img(640, 400, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white);
    auto rgb = [](int r, int g, int b) { return Rgb(r / 255.0, g / 255.0, b / 255.0); };
    auto stroke = [&](BrushKind kind, Rgb color, int size, std::initializer_list<QPointF> points) {
        auto it = points.begin();
        brushStrokeBegin(img, kind, color, size, *it);
        for (++it; it != points.end(); ++it)
            brushStrokeTo(*it);
        brushStrokeEnd();
    };
    auto shape = [&](ShapeKind kind, QRectF r, MediaKind fill, Rgb fillColor, MediaKind outline,
                     Rgb outlineColor, int size) {
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        const QPainterPath path = shapePath(kind, r.topLeft(), r.bottomRight());
        if (fill != MediaKind::None)
            mediaFillPath(p, fill, fillColor, size, path);
        if (outline != MediaKind::None)
            mediaStrokePath(p, outline, outlineColor, size, path, true);
    };

    // Sky: wide watercolour washes.
    for (int y = 18; y < 330; y += 34)
        stroke(BrushKind::Watercolor, rgb(153, 217, 234), 40,
               {{-10, double(y)}, {160, y + 6.0}, {330, y - 4.0}, {500, y + 5.0}, {650, double(y)}});
    // Sun with crayon rays.
    for (int i = 0; i < 12; ++i) {
        const double a = i * M_PI / 6.0;
        stroke(BrushKind::Crayon, rgb(255, 201, 14), 6,
               {{540 + 48 * qCos(a), 72 + 48 * qSin(a)}, {540 + 70 * qCos(a), 72 + 70 * qSin(a)}});
    }
    shape(ShapeKind::Oval, {500, 32, 80, 80}, MediaKind::Solid, rgb(255, 242, 0),
          MediaKind::Solid, rgb(255, 127, 39), 3);
    // Clouds.
    for (QPointF c : {QPointF(120, 60), QPointF(150, 52), QPointF(182, 62), QPointF(330, 96), QPointF(360, 88)})
        stroke(BrushKind::Airbrush, Rgb(1, 1, 1), 30, {c, c + QPointF(6, 2), c + QPointF(-4, 4)});
    // Hills.
    shape(ShapeKind::Oval, {-160, 250, 620, 320}, MediaKind::Oil, rgb(181, 230, 29),
          MediaKind::None, {}, 5);
    shape(ShapeKind::Oval, {260, 280, 560, 300}, MediaKind::Oil, rgb(34, 177, 76),
          MediaKind::None, {}, 5);
    // House.
    shape(ShapeKind::Rect, {150, 210, 150, 110}, MediaKind::Crayon, rgb(239, 228, 176),
          MediaKind::Solid, rgb(64, 48, 32), 3);
    shape(ShapeKind::Triangle, {136, 140, 178, 72}, MediaKind::Crayon, rgb(136, 0, 21),
          MediaKind::Solid, rgb(64, 48, 32), 3);
    shape(ShapeKind::Rect, {205, 262, 38, 58}, MediaKind::Solid, rgb(185, 122, 87),
          MediaKind::Solid, rgb(64, 48, 32), 3);
    for (double x : {164.0, 258.0})
        shape(ShapeKind::Rect, {x, 228, 30, 28}, MediaKind::Solid, rgb(153, 217, 234),
              MediaKind::Solid, rgb(64, 48, 32), 3);
    // Tree: the crown first, then the trunk into it.
    shape(ShapeKind::Oval, {386, 168, 96, 92}, MediaKind::Oil, rgb(34, 140, 60),
          MediaKind::None, {}, 5);
    for (QPointF c : {QPointF(412, 196), QPointF(448, 190), QPointF(432, 226), QPointF(458, 222)})
        stroke(BrushKind::Oil, rgb(60, 170, 80), 18, {c, c + QPointF(6, -2)});
    stroke(BrushKind::Oil, rgb(120, 72, 40), 14, {{434, 334}, {435, 290}, {434, 252}});
    // Flowers along the hill.
    for (QPointF c : {QPointF(60, 330), QPointF(92, 352), QPointF(330, 352), QPointF(372, 372),
                      QPointF(500, 360), QPointF(596, 384)}) {
        stroke(BrushKind::Crayon, rgb(34, 120, 50), 3, {c, c + QPointF(0, 16)});
        stroke(BrushKind::Regular, rgb(255, 174, 201), 9, {c, c + QPointF(1, 0)});
    }
    // A heart on the hill.
    shape(ShapeKind::Heart, {560, 330, 34, 30}, MediaKind::Solid, rgb(237, 28, 36),
          MediaKind::None, {}, 2);
    return img;
}

class TstMainWindow : public QObject {
    Q_OBJECT
private:
    static QString fixture(const QString &name)
    {
        const QString root = QFileInfo(QString::fromUtf8(__FILE__)).absolutePath();
        return root + QStringLiteral("/fixtures/") + name;
    }

private slots:
    void constructs()
    {
        MainWindow window;
        QVERIFY(window.editor() != nullptr);
        QVERIFY(window.canvas() != nullptr);
        QVERIFY(window.editor()->document.width() > 0);
        QVERIFY(window.editor()->document.height() > 0);
    }

    void opensImage()
    {
        MainWindow window;
        QVERIFY(window.openFile(fixture(QStringLiteral("photo.png"))));
        QCOMPARE(window.editor()->document.width(), 64);
        QCOMPARE(window.editor()->document.height(), 48);
        QCOMPARE(window.editor()->document.dirty, false);
    }

    void zoomClamps()
    {
        MainWindow window;
        CanvasView *canvas = window.canvas();
        canvas->setZoom(100.0);
        QCOMPARE(canvas->zoom(), 8.0);
        canvas->setZoom(0.001);
        QCOMPARE(canvas->zoom(), 0.125);
    }

    void customTitleBar()
    {
        qunsetenv("SEVENPAINT_NATIVE_DECORATIONS");
        MainWindow window;
        QVERIFY(window.windowFlags() & Qt::FramelessWindowHint);
        auto *bar = window.findChild<TitleBar *>();
        QVERIFY(bar);
        QVERIFY(bar->customDecorations());
        const auto buttons = bar->findChildren<CaptionButton *>();
        QCOMPARE(buttons.size(), 3);
        window.setWindowTitle(QStringLiteral("x.png - Paint"));
        auto *title = bar->findChild<QLabel *>();
        QVERIFY(title);
        bool found = false;
        for (QLabel *label : bar->findChildren<QLabel *>())
            found = found || label->text() == QStringLiteral("x.png - Paint");
        QVERIFY(found);
    }

    void nativeDecorationsFallback()
    {
        qputenv("SEVENPAINT_NATIVE_DECORATIONS", "1");
        MainWindow window;
        qunsetenv("SEVENPAINT_NATIVE_DECORATIONS");
        QVERIFY(!(window.windowFlags() & Qt::FramelessWindowHint));
        auto *bar = window.findChild<TitleBar *>();
        QVERIFY(bar);
        QVERIFY(!bar->customDecorations());
        for (CaptionButton *button : bar->findChildren<CaptionButton *>())
            QVERIFY(button->isHidden());
    }

    // Platform themes (Plasma's in particular) give widget classes their own
    // font; the theme must override those so the ribbon keeps Paint's 9 pt.
    void uiFontOverridesPlatformClassFonts()
    {
        QApplication::setFont(QFont(QStringLiteral("Serif"), 14), "QToolButton");
        QApplication::setFont(QFont(QStringLiteral("Serif"), 14), "QLabel");
        MainWindow window;
        QCOMPARE(QApplication::font("QToolButton"), QApplication::font());
        QCOMPARE(QApplication::font("QLabel"), QApplication::font());
        QCOMPARE(QApplication::font().pointSize(), 9);
    }

    // SEVENPAINT_DOCS_SCREENSHOT=<file.png>: the README screenshot, in the
    // theme the settings (XDG_CONFIG_HOME) choose.
    void docsScreenshot()
    {
        const QString path = qEnvironmentVariable("SEVENPAINT_DOCS_SCREENSHOT");
        if (path.isEmpty())
            QSKIP("set SEVENPAINT_DOCS_SCREENSHOT to write the README screenshot");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("Summer.png"));
        QVERIFY(docsArtwork().save(file));
        MainWindow window;
        window.editor()->setImage(QImage(file).convertToFormat(QImage::Format_ARGB32_Premultiplied), file);
        window.resize(1040, 640);
        window.show();
        QTest::qWait(150);
        QVERIFY(window.grab().save(path));
    }

    void screenshotForComparison()
    {
        const QString path = qEnvironmentVariable("SEVENPAINT_SCREENSHOT");
        if (path.isEmpty())
            QSKIP("set SEVENPAINT_SCREENSHOT to write a window image");
        MainWindow window;
        window.resize(1120, 620);
        window.show();
        QTest::qWait(100);
        QVERIFY(window.grab().save(path));
        if (auto *tabs = window.findChild<QTabBar *>(QStringLiteral("ribbonTabBar"))) {
            tabs->setCurrentIndex(1);
            QTest::qWait(50);
            QString viewPath = path;
            viewPath.replace(QStringLiteral(".png"), QStringLiteral("-view.png"));
            QVERIFY(window.grab().save(viewPath));
        }
    }

    void doubleClickDoesNotLeaveDragState()
    {
        MainWindow window;
        window.resize(800, 600);
        window.show();
        QTest::qWait(10);
        CanvasView *canvas = window.canvas();
        Editor *editor = window.editor();

        const QPoint pos(50, 50);
        QTest::mousePress(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseDClick(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseRelease(canvas->viewport(), Qt::LeftButton, Qt::NoModifier, pos);

        const QImage afterClicks = editor->document.image;
        QTest::mouseMove(canvas->viewport(), pos + QPoint(12, 12));
        QCOMPARE(editor->document.image, afterClicks);
    }

    void spaceReachesTheTextTool()
    {
        MainWindow window;
        window.resize(800, 600);
        window.show();
        QTest::qWait(10);
        CanvasView *canvas = window.canvas();
        Editor *editor = window.editor();
        FakeClipboard clipboard;
        editor->setClipboard(&clipboard);

        editor->tools().select(ToolId::Text);
        PointerEvent press;
        press.imagePos = QPointF(10, 10);
        editor->toolPress(press);
        PointerEvent motion;
        motion.imagePos = QPointF(300, 100);
        editor->toolMotion(motion);
        editor->toolRelease(motion);

        QTest::keyClicks(canvas, QStringLiteral("ab"));
        QTest::keyClick(canvas, Qt::Key_Space);
        QTest::keyClicks(canvas, QStringLiteral("c"));
        QTest::keyClick(canvas, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(canvas, Qt::Key_C, Qt::ControlModifier);

        QCOMPARE(clipboard.text(), QStringLiteral("ab c"));
    }

    void propertiesUnitsRoundTrip()
    {
        MainWindow window;
        PropertiesDialog dialog(window.editor());
        auto *units = dialog.findChild<QComboBox *>();
        const auto spins = dialog.findChildren<QSpinBox *>();
        QVERIFY(units);
        QCOMPARE(spins.size(), 2);

        spins[0]->setValue(300);
        spins[1]->setValue(150);
        units->setCurrentIndex(1);   // inches
        units->setCurrentIndex(2);   // centimetres
        units->setCurrentIndex(0);   // back to pixels
        QCOMPARE(spins[0]->value(), 300);
        QCOMPARE(spins[1]->value(), 150);
    }
};

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
