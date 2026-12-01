#include "core/io/convert.h"
#include "core/io/imageio.h"
#include "imagecompare.h"

#include <QtTest>

#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QTemporaryDir>

using namespace lp;

class TstIo : public QObject {
    Q_OBJECT
private:
    static QString testsDir()
    {
        return QFileInfo(QString::fromUtf8(__FILE__)).absolutePath();
    }

    static QString extension(const QString &format)
    {
        if (format == "jpeg")
            return QStringLiteral("jpg");
        if (format.startsWith("bmp"))
            return QStringLiteral("bmp");
        if (format == "tiff")
            return QStringLiteral("tif");
        return format;
    }

    void compareFormat(const QString &fixture, const QString &format)
    {
        const QString tests = testsDir();
        const QString input = tests + "/fixtures/" + fixture + ".png";
        const QString expected = tests + "/golden/legacy/convert/" + fixture + "-"
            + format + "." + extension(format);
        QVERIFY2(QFileInfo::exists(input), qPrintable(input));
        QVERIFY2(QFileInfo::exists(expected), qPrintable(expected));

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString output = dir.filePath(fixture + "-" + format + "." + extension(format));
        QString error;
        QVERIFY2(convertImage(input, output, format, &error), qPrintable(error));

        QImageReader legacyReader(expected);
        const QImage legacy = legacyReader.read();
        QImageReader qtReader(output);
        const QImage ported = qtReader.read();
        QVERIFY2(!legacy.isNull(), qPrintable(legacyReader.errorString()));
        QVERIFY2(!ported.isNull(), qPrintable(qtReader.errorString()));

        const auto diff = testutil::compareImages(legacy, ported);
        QVERIFY(diff.sameSize);
        QCOMPARE(diff.maxDifference, 0);
    }

private slots:
    void formatFromPath_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<QString>("format");
        QTest::newRow("png") << "a.png" << "png";
        QTest::newRow("jpeg") << "a.jpeg" << "jpeg";
        QTest::newRow("jpg") << "a.JPG" << "jpeg";
        QTest::newRow("bmp") << "a.bmp" << "bmp24";
        QTest::newRow("gif") << "a.gif" << "gif";
        QTest::newRow("tiff") << "a.tiff" << "tiff";
        QTest::newRow("ico") << "a.ico" << "ico";
        QTest::newRow("unknown") << "a.xyz" << "png";
    }

    void formatFromPath()
    {
        QFETCH(QString, path);
        QFETCH(QString, format);
        QCOMPARE(lp::formatFromPath(path), format);
    }

    void bmpAndGifMatchLegacy_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("format");
        for (const QString &fixture : { "photo", "colors12", "colors300", "alpha", "one" }) {
            for (const QString &format : { "bmp24", "bmp8", "bmp4", "bmp1", "gif" }) {
                QTest::addRow("%s-%s", qPrintable(fixture), qPrintable(format))
                    << fixture << format;
            }
        }
    }

    void bmpAndGifMatchLegacy()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, format);
        compareFormat(fixture, format);
    }

    void pngRoundTrip()
    {
        QImage image(37, 23, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.fillRect(QRect(3, 4, 10, 8), QColor(10, 200, 30));
        painter.end();

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("out.png"));
        QString error;
        QVERIFY2(saveImage(image, path, QStringLiteral("png"), 150, 150, &error),
                 qPrintable(error));

        QImage loaded;
        double dpiX = 0, dpiY = 0;
        QVERIFY2(loadImage(path, &loaded, &dpiX, &dpiY, &error), qPrintable(error));
        QCOMPARE(loaded.size(), image.size());
        const auto diff = testutil::compareImages(image, loaded);
        QVERIFY(diff.sameSize);
        QCOMPARE(diff.maxDifference, 0);
        QVERIFY(qAbs(dpiX - 150.0) < 1.0);
        QVERIFY(qAbs(dpiY - 150.0) < 1.0);
    }

    void jpegRoundTrip()
    {
        QImage image;
        double dpiX = 0, dpiY = 0;
        QString error;
        QVERIFY2(loadImage(testsDir() + QStringLiteral("/fixtures/photo.png"),
                          &image, &dpiX, &dpiY, &error), qPrintable(error));

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("out.jpg"));
        QVERIFY2(saveImage(image, path, QStringLiteral("jpeg"), 96, 96, &error),
                 qPrintable(error));

        QImage loaded;
        QVERIFY2(loadImage(path, &loaded, &dpiX, &dpiY, &error), qPrintable(error));
        QCOMPARE(loaded.size(), image.size());
        const auto diff = testutil::compareImages(image, loaded);
        QVERIFY(diff.sameSize);
        QVERIFY(diff.maxDifference <= 60);
        QVERIFY(diff.meanAbsDifference < 5.0);
    }

    void reportedFormatsAreWritable()
    {
        QImage image(16, 16, QImage::Format_ARGB32_Premultiplied);
        image.fill(QColor(12, 34, 56));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QStringList formats = supportedSaveFormats();
        for (const QString &format : formats) {
            const QString path = dir.filePath(QStringLiteral("out.") + extension(format));
            QString error;
            QVERIFY2(saveImage(image, path, format, 96, 96, &error),
                     qPrintable(format + QStringLiteral(": ") + error));
        }
    }
};

QTEST_MAIN(TstIo)
#include "tst_io.moc"
