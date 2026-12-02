#include "core/appinfo.h"
#include "core/settings.h"
#include "core/io/convert.h"
#include "ui/mainwindow.h"
#include "ui/theme.h"

#include "../../tests/selftest_sequence.h"

#include <QApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QTimer>

#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    // --convert runs without a window, and without a GUI platform: decoding,
    // flattening and encoding need only QImage, so it works headless and in
    // installs that don't ship the offscreen platform plugin.
    if (argc >= 2 && std::strcmp(argv[1], "--convert") == 0) {
        QCoreApplication app(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("jpsutton"));
        QCoreApplication::setApplicationName(QString::fromLatin1(lp::AppName));
        QCoreApplication::setApplicationVersion(QString::fromLatin1(lp::AppVersion));
        return lp::runConvert(argc, argv);
    }

    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("jpsutton"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("io.github.jpsutton"));
    QCoreApplication::setApplicationName(QString::fromLatin1(lp::AppName));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(lp::AppVersion));
    QGuiApplication::setDesktopFileName(QString::fromLatin1(lp::AppId));
    lp::Settings::migrateLegacy();

    lp::loadBundledFonts();
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/app.svg")));
    lp::applyTheme(app, lp::ThemeMode::Auto);

    lp::MainWindow window;
    window.show();
    if (argc > 1 && argv[1][0] != '-')
        window.openFile(QString::fromLocal8Bit(argv[1]));

    // SEVENPAINT_SELFTEST=<dir>: after the window exists (and the event loop has
    // settled), run the scripted sequence, write the PNGs, then quit.
    // SEVENPAINT_SELFTEST_START=<png> starts from that image instead of drawing
    // the pattern (CI compares the run across platforms).
    const QByteArray selftestDir = qgetenv("SEVENPAINT_SELFTEST");
    if (!selftestDir.isEmpty()) {
        const QString outDir = QString::fromLocal8Bit(selftestDir);
        const QString start = qEnvironmentVariable("SEVENPAINT_SELFTEST_START");
        QTimer::singleShot(500, &window, [&window, outDir, start] {
            if (start.isEmpty()) {
                selftest::runFullSequence(*window.editor(), outDir, {});
            } else {
                const QImage pattern(start);
                if (pattern.isNull()) {
                    std::fprintf(stderr, "sevenpaint: cannot read %s\n", qPrintable(start));
                    QCoreApplication::exit(1);
                    return;
                }
                selftest::runSequenceFrom(*window.editor(), pattern, outDir, {});
            }
            QCoreApplication::quit();
        });
    }
    return app.exec();
}
