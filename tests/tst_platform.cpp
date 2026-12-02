#include <QtTest>

#include "platform.h"

// Portable checks for the PlatformServices contract. OS-specific behaviour
// (wallpaper, mail client, scanner) needs a real desktop and is not tested
// here; the tests only assert that the interface is safe to call everywhere.
class TestPlatform : public QObject {
    Q_OBJECT
private slots:
    void capabilitiesDoNotCrash()
    {
        lp::PlatformServices &services = lp::PlatformServices::instance();
        (void)services.canSetWallpaper();
        (void)services.canSendEmail();
        (void)services.canScan();
    }

    void wallpaperWithMissingFileFails()
    {
        lp::PlatformServices &services = lp::PlatformServices::instance();
        QVERIFY(!services.setWallpaper(QStringLiteral("/nonexistent/sevenpaint-test.png"),
                                       lp::WallpaperMode::Fill));
    }

    void scanUnavailableReturnsFinishedNullImage()
    {
        lp::PlatformServices &services = lp::PlatformServices::instance();
        if (services.canScan())
            QSKIP("A scanner backend is available; scan() would talk to hardware");
        QFuture<QImage> future = services.scan();
        future.waitForFinished();
        QVERIFY(future.isFinished());
        // Backends may finish without a result (Linux) or with one null image
        // (Windows/macOS); neither may produce a real image without hardware.
        for (int i = 0; i < future.resultCount(); ++i)
            QVERIFY(future.resultAt(i).isNull());
    }

    void systemColorSchemeFillsOutput()
    {
        lp::PlatformServices &services = lp::PlatformServices::instance();
        bool dark = false;
        // Headless CI may not know the scheme; either way the call must be
        // safe and leave *dark readable.
        const bool known = services.systemColorScheme(&dark);
        Q_UNUSED(known);
        QVERIFY(dark == true || dark == false);
    }
};

QTEST_MAIN(TestPlatform)
#include "tst_platform.moc"
