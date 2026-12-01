// Per-OS desktop integration behind one interface. Unsupported features stay
// visible and disabled in the UI so the ribbon layout is identical.
#pragma once

#include <QFuture>
#include <QImage>
#include <QObject>
#include <QString>

namespace lp {

enum class WallpaperMode { Fill, Tile, Center };

class PlatformServices : public QObject {
    Q_OBJECT
public:
    static PlatformServices &instance();
    ~PlatformServices() override = default;

    virtual bool setWallpaper(const QString &path, WallpaperMode mode) = 0;
    virtual bool canSetWallpaper() const = 0;

    virtual bool sendEmail(const QString &path) = 0;
    virtual bool canSendEmail() const = 0;

    virtual QFuture<QImage> scan() = 0;
    virtual bool canScan() const = 0;

    virtual bool systemColorScheme(bool *dark) const = 0;

signals:
    void colorSchemeChanged(bool dark);
};

} // namespace lp
