#include "platform.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPromise>
#include <QSettings>
#include <QStyleHints>
#include <QString>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mapi.h>

namespace lp {

namespace {

// A finished future that carries one result. Used when scanning is not
// available: callers get an immediate, null image instead of an empty future.
QFuture<QImage> finishedWith(const QImage &image)
{
    QPromise<QImage> promise;
    promise.start();
    promise.addResult(image);
    promise.finish();
    return promise.future();
}

// WallpaperStyle / TileWallpaper values for HKCU\Control Panel\Desktop.
// Fill = stretch to fill (10/0), Tile = repeat (0/1), Center = (0/0).
void writeWallpaperStyle(WallpaperMode mode)
{
    QSettings desktop(QStringLiteral("HKEY_CURRENT_USER\\Control Panel\\Desktop"),
                      QSettings::NativeFormat);
    QString style = QStringLiteral("0");
    QString tile = QStringLiteral("0");
    switch (mode) {
    case WallpaperMode::Fill:
        style = QStringLiteral("10");
        break;
    case WallpaperMode::Tile:
        tile = QStringLiteral("1");
        break;
    case WallpaperMode::Center:
        break;
    }
    desktop.setValue(QStringLiteral("WallpaperStyle"), style);
    desktop.setValue(QStringLiteral("TileWallpaper"), tile);
    desktop.sync();
}

// MAPISendMailW from MAPI32.dll. Resolved at run time so that a missing or
// stub MAPI does not stop the program from loading. Falls back to the ANSI
// entry point when a client only exports MAPISendMail.
bool sendMailWithAttachment(const QString &path)
{
    HMODULE mapi = LoadLibraryW(L"MAPI32.DLL");
    if (!mapi)
        return false;

    const QString nativePath = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());
    const std::wstring widePath(reinterpret_cast<const wchar_t *>(nativePath.utf16()),
                                static_cast<size_t>(nativePath.size()));

    MapiFileDescW file = {};
    file.nPosition = static_cast<ULONG>(-1);
    file.lpszPathName = const_cast<LPWSTR>(widePath.c_str());

    MapiMessageW message = {};
    message.lpFiles = &file;
    message.nFileCount = 1;

    using SendMailW = ULONG(WINAPI *)(LHANDLE, ULONG_PTR, lpMapiMessageW, FLAGS, ULONG);
    bool ok = false;
    if (auto sendMailW = reinterpret_cast<SendMailW>(
            reinterpret_cast<void *>(GetProcAddress(mapi, "MAPISendMailW")))) {
        ok = sendMailW(0, 0, &message, MAPI_LOGON_UI | MAPI_DIALOG, 0) == SUCCESS_SUCCESS;

    } else if (auto sendMailA = reinterpret_cast<ULONG(WINAPI *)(LHANDLE, ULONG_PTR,
                                                                 lpMapiMessageA, FLAGS, ULONG)>(
                   reinterpret_cast<void *>(GetProcAddress(mapi, "MAPISendMail")))) {
        const QByteArray ansiPath = nativePath.toLocal8Bit();
        MapiFileDescA fileA = {};
        fileA.nPosition = static_cast<ULONG>(-1);
        fileA.lpszPathName = const_cast<LPSTR>(ansiPath.constData());
        MapiMessageA messageA = {};
        messageA.lpFiles = &fileA;
        messageA.nFileCount = 1;
        ok = sendMailA(0, 0, &messageA, MAPI_LOGON_UI | MAPI_DIALOG, 0) == SUCCESS_SUCCESS;
    }

    FreeLibrary(mapi);
    return ok;
}

class PlatformServicesWindows final : public PlatformServices {
public:
    PlatformServicesWindows()
    {
        if (auto *hints = QGuiApplication::styleHints()) {
            QObject::connect(hints, &QStyleHints::colorSchemeChanged, this,
                             [this](Qt::ColorScheme scheme) {
                                 emit colorSchemeChanged(scheme == Qt::ColorScheme::Dark);
                             });
        }
    }

    bool setWallpaper(const QString &path, WallpaperMode mode) override
    {
        if (!QFileInfo::exists(path))
            return false;
        writeWallpaperStyle(mode);
        const QString nativePath = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());
        const BOOL ok = SystemParametersInfoW(
            SPI_SETDESKWALLPAPER, 0,
            reinterpret_cast<PVOID>(const_cast<wchar_t *>(nativePath.utf16())),
            SPIF_UPDATEINIFILE | SPIF_SENDWININICHANGE);
        return ok != FALSE;
    }

    bool canSetWallpaper() const override { return true; }

    bool sendEmail(const QString &path) override
    {
        if (!QFileInfo::exists(path))
            return false;
        return sendMailWithAttachment(path);
    }

    // Windows always has some MAPI client registered; the send itself can
    // still fail and is reported by sendEmail().
    bool canSendEmail() const override { return true; }

    QFuture<QImage> scan() override
    {
        // WIA scanning is not implemented in the first release (plan Q3).
        // canScan() reports false so the UI disables the item.
        return finishedWith(QImage());
    }

    bool canScan() const override { return false; }

    bool systemColorScheme(bool *dark) const override
    {
        if (!dark)
            return false;
        const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
        if (scheme != Qt::ColorScheme::Unknown) {
            *dark = scheme == Qt::ColorScheme::Dark;
            return true;
        }
        // QStyleHints does not always read the personalisation setting.
        QSettings personalize(
            QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
            QSettings::NativeFormat);
        const QVariant light = personalize.value(QStringLiteral("AppsUseLightTheme"));
        if (!light.isValid())
            return false;
        *dark = light.toInt() == 0;
        return true;
    }
};

} // namespace

PlatformServices &PlatformServices::instance()
{
    static PlatformServicesWindows services;
    return services;
}

} // namespace lp
