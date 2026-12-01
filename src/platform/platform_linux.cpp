#include "platform.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QProcess>
#include <QStandardPaths>
#include <QStyleHints>
#include <QUrl>

namespace lp {

namespace {

class PlatformServicesLinux final : public PlatformServices {
public:
    bool setWallpaper(const QString &path, WallpaperMode mode) override
    {
        if (!QFileInfo::exists(path))
            return false;
        const QString uri = QUrl::fromLocalFile(path).toString();
        QString option = QStringLiteral("zoom");
        if (mode == WallpaperMode::Tile)
            option = QStringLiteral("wallpaper");
        else if (mode == WallpaperMode::Center)
            option = QStringLiteral("centered");
        const bool ok1 = QProcess::startDetached(QStringLiteral("gsettings"),
            { QStringLiteral("set"), QStringLiteral("org.gnome.desktop.background"),
              QStringLiteral("picture-uri"), uri });
        const bool ok2 = QProcess::startDetached(QStringLiteral("gsettings"),
            { QStringLiteral("set"), QStringLiteral("org.gnome.desktop.background"),
              QStringLiteral("picture-options"), option });
        return ok1 && ok2;
    }

    bool canSetWallpaper() const override
    {
        return !QStandardPaths::findExecutable(QStringLiteral("gsettings")).isEmpty();
    }

    bool sendEmail(const QString &path) override
    {
        return QProcess::startDetached(QStringLiteral("xdg-email"),
                                       { QStringLiteral("--attach"), path });
    }

    bool canSendEmail() const override
    {
        return !QStandardPaths::findExecutable(QStringLiteral("xdg-email")).isEmpty();
    }

    QFuture<QImage> scan() override
    {
        // The asynchronous scanimage pipeline is implemented by A9.
        return {};
    }

    bool canScan() const override
    {
        return !QStandardPaths::findExecutable(QStringLiteral("scanimage")).isEmpty();
    }

    bool systemColorScheme(bool *dark) const override
    {
        const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
        if (scheme == Qt::ColorScheme::Unknown) {
            if (dark)
                *dark = false;
            return false;
        }
        if (dark)
            *dark = scheme == Qt::ColorScheme::Dark;
        return true;
    }
};

} // namespace

PlatformServices &PlatformServices::instance()
{
    static PlatformServicesLinux services;
    return services;
}

} // namespace lp
