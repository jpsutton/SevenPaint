#include "core/imageops.h"
#include "core/prng.h"

#include <QtTest>

using namespace lp;

class TstSmoke : public QObject {
    Q_OBJECT
private slots:
    void rotateSwapSize()
    {
        const QImage src = newImage(4, 2, Rgb(1, 0, 0));
        const QImage out = rotateImage(src, 1);
        QCOMPARE(out.size(), QSize(2, 4));
    }

    void invertFlipsPixels()
    {
        QImage image = newImage(2, 2, Rgb(0, 0, 0));
        invertImage(image);
        QCOMPARE(image.pixelColor(0, 0), QColor(Qt::white));
    }

    void pcgIsDeterministic()
    {
        Pcg32 a(42), b(42);
        for (int i = 0; i < 100; ++i)
            QCOMPARE(a.next(), b.next());
    }
};

QTEST_MAIN(TstSmoke)
#include "tst_smoke.moc"
