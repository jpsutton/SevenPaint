#include "platform.h"

namespace lp {

namespace {

class PlatformServicesWindows final : public PlatformServices {
public:
    bool setWallpaper(const QString &, WallpaperMode) override { return false; }
    bool canSetWallpaper() const override { return false; }
    bool sendEmail(const QString &) override { return false; }
    bool canSendEmail() const override { return false; }
    QFuture<QImage> scan() override { return {}; }
    bool canScan() const override { return false; }
    bool systemColorScheme(bool *dark) const override
    {
        if (dark)
            *dark = false;
        return false;
    }
};

} // namespace

PlatformServices &PlatformServices::instance()
{
    static PlatformServicesWindows services;
    return services;
}

} // namespace lp
