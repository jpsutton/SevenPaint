#include "core/clipboardport.h"
#include "core/editor.h"
#include "core/tools/toolmanager.h"
#include "ui/canvasview.h"
#include "ui/dialogs/properties.h"
#include "ui/mainwindow.h"
#include "ui/titlebar.h"

#include <QtTest>

#include <QComboBox>
#include <QFileInfo>
#include <QLabel>
#include <QSpinBox>
#include <QTabBar>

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
        qunsetenv("LINPAINT_NATIVE_DECORATIONS");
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
        qputenv("LINPAINT_NATIVE_DECORATIONS", "1");
        MainWindow window;
        qunsetenv("LINPAINT_NATIVE_DECORATIONS");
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

    void screenshotForComparison()
    {
        const QString path = qEnvironmentVariable("LINPAINT_SCREENSHOT");
        if (path.isEmpty())
            QSKIP("set LINPAINT_SCREENSHOT to write a window image");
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
