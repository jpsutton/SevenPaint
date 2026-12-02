#include "ui/cursors.h"
#include "ui/icons.h"
#include "ui/theme.h"

#include <QFile>
#include <QFontDatabase>
#include <QtTest>

using namespace lp;

class TstIcons : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        loadBundledFonts();
    }

    void allNamesRender()
    {
        const QStringList names = iconNames();
        QVERIFY2(names.size() >= 57, qPrintable(QString::number(names.size())));
        for (const QString &name : names) {
            const QPixmap pixmap = iconPixmap(name, 16, false);
            QVERIFY2(!pixmap.isNull(), qPrintable(name));
            const QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
            bool painted = false;
            for (int y = 0; y < image.height() && !painted; ++y) {
                for (int x = 0; x < image.width(); ++x) {
                    if (qAlpha(image.pixel(x, y)) != 0) {
                        painted = true;
                        break;
                    }
                }
            }
            QVERIFY2(painted, qPrintable(name));
        }
    }

    void darkModeLiftsDarkIcons()
    {
        const QImage light = iconPixmap(QStringLiteral("pencil"), 32, false).toImage();
        const QImage dark = iconPixmap(QStringLiteral("pencil"), 32, true).toImage();
        QVERIFY(light != dark);
    }

    void fontResourcesLoad()
    {
        const QStringList families = loadBundledFonts();
        QVERIFY(families.contains(QStringLiteral("Carlito")));
        QVERIFY(families.contains(QStringLiteral("Selawik")));
        QVERIFY(QFontDatabase::families().contains(QStringLiteral("Carlito")));
        QVERIFY(QFile::exists(QStringLiteral(":/fonts/OFL-Carlito.txt")));
        QVERIFY(QFile::exists(QStringLiteral(":/fonts/OFL-Selawik.txt")));
        QCOMPARE(textFontFamily(), QStringLiteral("Carlito"));
    }

    void qssComesFromResource()
    {
        const QString light = themeStyleSheet(false);
        const QString dark = themeStyleSheet(true);
        QVERIFY(light.contains(QStringLiteral("ribbonTabBar")));
        QVERIFY(dark.contains(QStringLiteral("ribbonTabBar")));
        QVERIFY(light.contains(QStringLiteral("#F0F0F0")));   // status bar
        QVERIFY(dark.contains(QStringLiteral("#262A30")));
        QVERIFY(light != dark);
    }

    void pixmapCacheReusesKey()
    {
        QCOMPARE(iconCacheKey(QStringLiteral("zoom"), 16, false, 2.0),
                 iconCacheKey(QStringLiteral("zoom"), 16, false, 2.0));
        QVERIFY(iconCacheKey(QStringLiteral("zoom"), 16, false, 2.0)
                != iconCacheKey(QStringLiteral("zoom"), 16, true, 2.0));

        const QPixmap first = iconPixmap(QStringLiteral("zoom"), 16, false, 2.0);
        const QPixmap second = iconPixmap(QStringLiteral("zoom"), 16, false, 2.0);
        QCOMPARE(first.cacheKey(), second.cacheKey());
        QCOMPARE(first.devicePixelRatio(), 2.0);

        const QPixmap other = iconPixmap(QStringLiteral("zoom"), 16, false, 1.0);
        QVERIFY(first.cacheKey() != other.cacheKey());
    }

    void iconEngineReturnsPixmap()
    {
        const QIcon result = icon(QStringLiteral("save"), 16, false);
        QVERIFY(!result.isNull());
        QVERIFY(!result.pixmap(16, 16).isNull());
    }

    void cursorHotspots()
    {
        QCOMPARE(cursorHotspot(CursorKind::Pencil), QPoint(2, 21));
        QCOMPARE(cursorHotspot(CursorKind::Fill), QPoint(3, 19));
        QCOMPARE(cursorHotspot(CursorKind::Picker), QPoint(2, 21));
        QCOMPARE(cursorHotspot(CursorKind::Zoom), QPoint(9, 9));
        QCOMPARE(cursorHotspot(CursorKind::Arrow), QPoint(-1, -1));

        const QCursor pencil = cursorFor(CursorKind::Pencil);
        QCOMPARE(pencil.hotSpot(), QPoint(2, 21));
        QVERIFY(!pencil.pixmap().isNull());
    }
};

QTEST_MAIN(TstIcons)
#include "tst_icons.moc"
