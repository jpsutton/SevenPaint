#include "core/recent.h"
#include "core/settings.h"

#include <QtTest>

#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>

using namespace lp;

class TstSettings : public QObject {
    Q_OBJECT
private slots:
#ifdef Q_OS_LINUX
    // GenericConfigLocation follows XDG_CONFIG_HOME on Linux only.
    void migratesLinpaintSettings()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray saved = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", dir.path().toUtf8());

        QVERIFY(!Settings::migrateLegacy()); // nothing to migrate
        QVERIFY(QDir().mkpath(dir.path() + QStringLiteral("/linpaint")));
        QFile legacy(dir.path() + QStringLiteral("/linpaint/settings.ini"));
        QVERIFY(legacy.open(QIODevice::WriteOnly));
        legacy.write("[View]\nTheme=dark\n");
        legacy.close();

        QCOMPARE(Settings::filePath(), dir.path() + QStringLiteral("/sevenpaint/settings.ini"));
        QVERIFY(Settings::migrateLegacy());
        QVERIFY(QFileInfo::exists(Settings::filePath()));
        QCOMPARE(readSettings(Settings::filePath()).theme, ThemeMode::Dark);
        QVERIFY(!Settings::migrateLegacy()); // never overwrites

        if (saved.isNull())
            qunsetenv("XDG_CONFIG_HOME");
        else
            qputenv("XDG_CONFIG_HOME", saved);
    }
#endif

    void legacyIniParses()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write(
            "[View]\n"
            "ShowRulers=true\n"
            "ShowStatusBar=false\n"
            "ShowGrid=true\n"
            "Theme=dark\n"
            "BMPWidth=800\n"
            "BMPHeight=600\n"
            "[Text]\n"
            "TypeFaceName=Calibri\n"
            "PointSize=14\n"
            "Bold=true\n"
            "Italic=true\n"
            "Underline=true\n"
            "Strikeout=true\n"
            "[Colors]\n"
            "Custom=FF0000;00FF00;0000FF;ABCDEF\n");
        file.close();

        const Settings settings = readSettings(path);
        QCOMPARE(settings.showRulers, true);
        QCOMPARE(settings.showStatus, false);
        QCOMPARE(settings.showGrid, true);
        QCOMPARE(settings.theme, ThemeMode::Dark);
        QCOMPARE(settings.bmpWidth, 800);
        QCOMPARE(settings.bmpHeight, 600);
        QCOMPARE(settings.fontFamily, QStringLiteral("Calibri"));
        QCOMPARE(settings.fontSize, 14);
        QCOMPARE(settings.bold, true);
        QCOMPARE(settings.italic, true);
        QCOMPARE(settings.underline, true);
        QCOMPARE(settings.strike, true);
        QCOMPARE(settings.customCount, 4);
        QCOMPARE(settings.custom[0], Rgb(1.0, 0.0, 0.0));
        QCOMPARE(settings.custom[1], Rgb(0.0, 1.0, 0.0));
        QCOMPARE(settings.custom[2], Rgb(0.0, 0.0, 1.0));
        QCOMPARE(settings.custom[3], Rgb(0xAB / 255.0, 0xCD / 255.0, 0xEF / 255.0));
    }

    void bmpSizeAboveLimitIgnored()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("[View]\nBMPWidth=6000\nBMPHeight=400\n");
        file.close();

        const Settings settings = readSettings(path);
        QCOMPARE(settings.bmpWidth, 0);
        QCOMPARE(settings.bmpHeight, 0);
    }

    void customListCappedAtTen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        file.write("[Colors]\nCustom=000001;000002;000003;000004;000005;"
                   "000006;000007;000008;000009;00000A;00000B\n");
        file.close();

        const Settings settings = readSettings(path);
        QCOMPARE(settings.customCount, NCustomColors);
    }

    void roundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("sub/settings.ini"));

        Settings expected;
        expected.showRulers = false;
        expected.showStatus = false;
        expected.showGrid = true;
        expected.theme = ThemeMode::Light;
        expected.bmpWidth = 320;
        expected.bmpHeight = 240;
        expected.fontFamily = QStringLiteral("Selawik");
        expected.fontSize = 17;
        expected.bold = true;
        expected.underline = true;
        expected.customCount = 2;
        expected.custom[0] = Rgb(1.0, 0.5, 0.25);
        expected.custom[1] = Rgb::fromRgb(qRgb(0x12, 0x34, 0x56));
        writeSettings(expected, path);
        QVERIFY(QFile::exists(path));

        const Settings actual = readSettings(path);
        QCOMPARE(actual.showRulers, expected.showRulers);
        QCOMPARE(actual.showStatus, expected.showStatus);
        QCOMPARE(actual.showGrid, expected.showGrid);
        QCOMPARE(actual.theme, expected.theme);
        QCOMPARE(actual.bmpWidth, expected.bmpWidth);
        QCOMPARE(actual.bmpHeight, expected.bmpHeight);
        QCOMPARE(actual.fontFamily, expected.fontFamily);
        QCOMPARE(actual.fontSize, expected.fontSize);
        QCOMPARE(actual.bold, expected.bold);
        QCOMPARE(actual.italic, expected.italic);
        QCOMPARE(actual.underline, expected.underline);
        QCOMPARE(actual.strike, expected.strike);
        QCOMPARE(actual.customCount, expected.customCount);
        QCOMPARE(actual.custom[0].toRgb(), expected.custom[0].toRgb());
        QCOMPARE(actual.custom[1].toRgb(), expected.custom[1].toRgb());
    }

    void recentCapAndDedup()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        RecentFiles recent(path);
        QStringList added;
        for (int i = 0; i < 12; ++i) {
            const QString entry = dir.filePath(QStringLiteral("pic%1.png").arg(i));
            added.append(entry);
            recent.add(entry);
        }
        QCOMPARE(recent.entries().size(), RecentFiles::MaxEntries);
        QCOMPARE(recent.entries().first(), added.last());
        QCOMPARE(recent.entries().last(), added.at(added.size() - RecentFiles::MaxEntries));

        const QString duplicate = added.at(5);
        recent.add(duplicate);
        QCOMPARE(recent.entries().size(), RecentFiles::MaxEntries);
        QCOMPARE(recent.entries().first(), duplicate);
        QCOMPARE(recent.entries().count(duplicate), 1);
    }

    void recentPersists()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        const QString a = dir.filePath(QStringLiteral("a.png"));
        const QString b = dir.filePath(QStringLiteral("b.png"));
        {
            RecentFiles recent(path);
            recent.add(a);
            recent.add(b);
        }
        RecentFiles reloaded(path);
        QCOMPARE(reloaded.entries(), QStringList({ b, a }));
    }
};

QTEST_MAIN(TstSettings)
#include "tst_settings.moc"
