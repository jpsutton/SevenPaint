#include "core/io/convert.h"
#include "core/io/imageio.h"
#include "imagecompare.h"

#include <QtTest>

#include <QFileInfo>
#include <QImageReader>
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
};

QTEST_MAIN(TstIo)
#include "tst_io.moc"
