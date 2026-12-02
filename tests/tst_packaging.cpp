#include <QtTest>

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace {

QByteArray readFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

QString desktopValue(const QByteArray& desktop, const QString& key)
{
    const QRegularExpression re(QStringLiteral("^%1=(.*)$").arg(key),
                                QRegularExpression::MultilineOption);
    const QRegularExpressionMatch match = re.match(QString::fromUtf8(desktop));
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

QString xmlValue(const QByteArray& xml, const QString& tag)
{
    const QRegularExpression re(QStringLiteral("<%1[^>]*>([^<]+)</%1>").arg(tag));
    const QRegularExpressionMatch match = re.match(QString::fromUtf8(xml));
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

} // namespace

class TstPackaging : public QObject {
    Q_OBJECT
private slots:
    void desktopAndMetainfoAgree()
    {
        const QString desktopPath = QFINDTESTDATA("../flatpak/io.github.jpsutton.SevenPaint.desktop");
        const QString metainfoPath =
            QFINDTESTDATA("../flatpak/io.github.jpsutton.SevenPaint.metainfo.xml");
        QVERIFY(!desktopPath.isEmpty());
        QVERIFY(!metainfoPath.isEmpty());

        const QByteArray desktop = readFile(desktopPath);
        const QByteArray metainfo = readFile(metainfoPath);
        QVERIFY(!desktop.isEmpty());
        QVERIFY(!metainfo.isEmpty());

        const QString appId = xmlValue(metainfo, QStringLiteral("id"));
        QVERIFY(!appId.isEmpty());
        QCOMPARE(desktopValue(desktop, QStringLiteral("Icon")), appId);
        QCOMPARE(xmlValue(metainfo, QStringLiteral("launchable")), appId + QStringLiteral(".desktop"));
        QCOMPARE(xmlValue(metainfo, QStringLiteral("name")),
                 desktopValue(desktop, QStringLiteral("Name")));

        const QString exec = desktopValue(desktop, QStringLiteral("Exec"));
        QCOMPARE(exec.section(QLatin1Char(' '), 0, 0), QStringLiteral("sevenpaint"));
    }

    void iconFilesMatchAppId()
    {
        const QString manifestPath = QFINDTESTDATA("../flatpak/io.github.jpsutton.SevenPaint.yml");
        const QString svgPath = QFINDTESTDATA("../flatpak/io.github.jpsutton.SevenPaint.svg");
        QVERIFY(!manifestPath.isEmpty());
        QVERIFY(!svgPath.isEmpty());

        const QString appId = QFileInfo(svgPath).completeBaseName();
        QVERIFY(!appId.isEmpty());
        const QByteArray manifest = readFile(manifestPath);
        QVERIFY(manifest.contains("app-id: " + appId.toUtf8()));
        QVERIFY(manifest.contains("command: sevenpaint"));
        QVERIFY(manifest.contains("runtime: org.kde.Platform"));
        QVERIFY(manifest.contains("buildsystem: cmake-ninja"));
    }

    void windowsIconResource()
    {
        const QString icoPath = QFINDTESTDATA("../resources/sevenpaint.ico");
        const QString rcPath = QFINDTESTDATA("../resources/sevenpaint.rc.in");
        QVERIFY(!icoPath.isEmpty());
        QVERIFY(!rcPath.isEmpty());

        const QByteArray ico = readFile(icoPath);
        QVERIFY(ico.size() > 6);
        QCOMPARE(ico.left(4), QByteArray("\x00\x00\x01\x00", 4));
        QVERIFY(readFile(rcPath).contains("sevenpaint.ico"));
    }

    void macosIconResource()
    {
        const QString icnsPath = QFINDTESTDATA("../resources/sevenpaint.icns");
        const QString plistPath = QFINDTESTDATA("../resources/Info.plist.in");
        QVERIFY(!icnsPath.isEmpty());
        QVERIFY(!plistPath.isEmpty());

        const QByteArray icns = readFile(icnsPath);
        QVERIFY(icns.size() > 8);
        QCOMPARE(icns.left(4), QByteArray("icns"));
        const quint32 declared = (quint32(quint8(icns[4])) << 24)
            | (quint32(quint8(icns[5])) << 16)
            | (quint32(quint8(icns[6])) << 8)
            | quint32(quint8(icns[7]));
        QCOMPARE(declared, quint32(icns.size()));
        QVERIFY(readFile(plistPath).contains("@MACOSX_BUNDLE_ICON_FILE@"));
    }

    void cmakeInstallsAppIdNames()
    {
        const QString cmakePath = QFINDTESTDATA("../CMakeLists.txt");
        QVERIFY(!cmakePath.isEmpty());
        const QByteArray cmake = readFile(cmakePath);
        QVERIFY(cmake.contains("io.github.jpsutton.SevenPaint.desktop"));
        QVERIFY(cmake.contains("flatpak/io.github.jpsutton.SevenPaint.metainfo.xml"));
        QVERIFY(cmake.contains("flatpak/io.github.jpsutton.SevenPaint.svg"));
        QVERIFY(cmake.contains("qt_generate_deploy_app_script")
                || cmake.contains("SevenPaintDeploy.cmake"));
    }
};

QTEST_MAIN(TstPackaging)
#include "tst_packaging.moc"
