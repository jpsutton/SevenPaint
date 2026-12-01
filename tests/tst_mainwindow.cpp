#include "core/editor.h"
#include "ui/canvasview.h"
#include "ui/mainwindow.h"

#include <QtTest>

#include <QFileInfo>

using namespace lp;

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
};

QTEST_MAIN(TstMainWindow)
#include "tst_mainwindow.moc"
