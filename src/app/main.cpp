#include "core/appinfo.h"
#include "core/io/convert.h"
#include "ui/mainwindow.h"
#include "ui/theme.h"

#include <QApplication>
#include <QGuiApplication>

#include <cstring>

int main(int argc, char **argv)
{
    // --convert runs before any window exists.
    if (argc >= 2 && std::strcmp(argv[1], "--convert") == 0) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
        QGuiApplication app(argc, argv);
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

    lp::applyTheme(app, lp::ThemeMode::Auto);

    lp::MainWindow window;
    window.show();
    if (argc > 1 && argv[1][0] != '-')
        window.openFile(QString::fromLocal8Bit(argv[1]));
    return app.exec();
}
