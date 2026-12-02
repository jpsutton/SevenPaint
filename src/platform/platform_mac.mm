#include "platform.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPromise>
#include <QStyleHints>
#include <QUrl>

#include <Cocoa/Cocoa.h>

namespace lp {

namespace {

QFuture<QImage> finishedWith(const QImage &image)
{
    QPromise<QImage> promise;
    promise.start();
    promise.addResult(image);
    promise.finish();
    return promise.future();
}

class PlatformServicesMac final : public PlatformServices {
public:
    PlatformServicesMac()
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
        @autoreleasepool {
            NSURL *url = [NSURL fileURLWithPath:QFileInfo(path).absoluteFilePath().toNSString()];
            NSScreen *screen = [NSScreen mainScreen];
            if (!screen || !url)
                return false;

            NSNumber *scaling = @(NSImageScaleProportionallyUpOrDown);
            NSNumber *clipping = @YES;
            switch (mode) {
            case WallpaperMode::Fill:
                scaling = @(NSImageScaleProportionallyUpOrDown);
                clipping = @YES;
                break;
            case WallpaperMode::Tile:
                scaling = @(NSImageScaleNone);
                clipping = @YES;
                break;
            case WallpaperMode::Center:
                scaling = @(NSImageScaleNone);
                clipping = @NO;
                break;
            }
            NSDictionary *options = @{
                NSWorkspaceDesktopImageScalingKey : scaling,
                NSWorkspaceDesktopImageAllowClippingKey : clipping,
                NSWorkspaceDesktopImageFillColorKey : [NSColor blackColor],
            };
            NSError *error = nil;
            const BOOL ok = [[NSWorkspace sharedWorkspace] setDesktopImageURL:url
                                                                     forScreen:screen
                                                                       options:options
                                                                         error:&error];
            return ok == YES;
        }
    }

    bool canSetWallpaper() const override { return true; }

    bool sendEmail(const QString &path) override
    {
        if (!QFileInfo::exists(path))
            return false;
        @autoreleasepool {
            NSSharingService *service = [NSSharingService
                sharingServiceNamed:NSSharingServiceNameComposeEmail];
            if (!service)
                return false;
            NSURL *url = [NSURL fileURLWithPath:QFileInfo(path).absoluteFilePath().toNSString()];
            [service performWithItems:@[ url ]];
            return true;
        }
    }

    bool canSendEmail() const override
    {
        return [NSSharingService sharingServiceNamed:NSSharingServiceNameComposeEmail] != nil;
    }

    QFuture<QImage> scan() override
    {
        // ImageCaptureCore scanning is not implemented in the first release
        // (plan Q3). canScan() reports false so the UI disables the item.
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
        @autoreleasepool {
            NSString *style = [[NSUserDefaults standardUserDefaults]
                stringForKey:@"AppleInterfaceStyle"];
            *dark = style != nil && [style caseInsensitiveCompare:@"Dark"] == NSOrderedSame;
            return true;
        }
    }
};

} // namespace

PlatformServices &PlatformServices::instance()
{
    static PlatformServicesMac services;
    return services;
}

} // namespace lp
