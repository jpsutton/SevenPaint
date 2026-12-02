#include "platform.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QProcess>
#include <QPromise>
#include <QStandardPaths>
#include <QStyleHints>
#include <QUrl>
#include <QVariantMap>

#include <memory>

namespace lp {

namespace {

static bool parseColorScheme(const QVariant &value, bool *dark)
{
    QVariant v = value;
    if (v.metaType() == QMetaType::fromType<QDBusVariant>())
        v = v.value<QDBusVariant>().variant();
    if (!v.isValid())
        return false;
    bool ok = false;
    const uint scheme = v.toUInt(&ok);
    if (!ok)
        return false;
    *dark = scheme == 1;  // 0 = no preference, 1 = prefer dark, 2 = prefer light
    return scheme != 0;
}

class PlatformServicesLinux final : public PlatformServices {
    Q_OBJECT
public:
    PlatformServicesLinux()
    {
        QDBusConnection::sessionBus().connect(
            QStringLiteral("org.freedesktop.portal.Desktop"),
            QStringLiteral("/org/freedesktop/portal/desktop"),
            QStringLiteral("org.freedesktop.portal.Settings"),
            QStringLiteral("SettingChanged"),
            this,
            SLOT(portalSettingChanged(QString, QString, QDBusVariant)));
        readPortalColorScheme();
    }

    bool setWallpaper(const QString &path, WallpaperMode mode) override
    {
        if (!QFileInfo::exists(path))
            return false;

        bool portalOk = false;
        QDBusMessage message = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.portal.Desktop"),
            QStringLiteral("/org/freedesktop/portal/desktop"),
            QStringLiteral("org.freedesktop.portal.Wallpaper"),
            QStringLiteral("SetWallpaperFile"));
        message << QString() << QUrl::fromLocalFile(path).toString() << QVariantMap();
        const QDBusMessage reply = QDBusConnection::sessionBus().call(
            message, QDBus::Block, 5000);
        portalOk = reply.type() == QDBusMessage::ReplyMessage;

        const QString gsettings = QStandardPaths::findExecutable(QStringLiteral("gsettings"));
        if (gsettings.isEmpty())
            return portalOk;

        QString option = QStringLiteral("zoom");
        if (mode == WallpaperMode::Tile)
            option = QStringLiteral("wallpaper");
        else if (mode == WallpaperMode::Center)
            option = QStringLiteral("centered");

        bool ok = true;
        if (!portalOk) {
            ok = QProcess::startDetached(gsettings,
                { QStringLiteral("set"), QStringLiteral("org.gnome.desktop.background"),
                  QStringLiteral("picture-uri"), QUrl::fromLocalFile(path).toString() }) && ok;
        }
        ok = QProcess::startDetached(gsettings,
            { QStringLiteral("set"), QStringLiteral("org.gnome.desktop.background"),
              QStringLiteral("picture-options"), option }) && ok;
        return ok || portalOk;
    }

    bool canSetWallpaper() const override
    {
        QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
        const bool portal = bus && bus->isServiceRegistered(QStringLiteral("org.freedesktop.portal.Desktop"));
        return portal || !QStandardPaths::findExecutable(QStringLiteral("gsettings")).isEmpty();
    }

    bool sendEmail(const QString &path) override
    {
        const QString program = QStandardPaths::findExecutable(QStringLiteral("xdg-email"));
        if (program.isEmpty())
            return false;
        return QProcess::startDetached(program, { QStringLiteral("--attach"), path });
    }

    bool canSendEmail() const override
    {
        return !QStandardPaths::findExecutable(QStringLiteral("xdg-email")).isEmpty();
    }

    QFuture<QImage> scan() override
    {
        auto promise = std::make_shared<QPromise<QImage>>();
        promise->start();
        QFuture<QImage> future = promise->future();

        const QString program = QStandardPaths::findExecutable(QStringLiteral("scanimage"));
        if (program.isEmpty()) {
            promise->finish();
            return future;
        }

        auto *process = new QProcess(this);
        auto finished = std::make_shared<bool>(false);
        auto finishWith = [process, promise, finished](const QImage &image) {
            if (*finished)
                return;
            *finished = true;
            promise->addResult(image);
            promise->finish();
            process->deleteLater();
        };

        QObject::connect(process, &QProcess::finished, this,
                         [process, finishWith](int code, QProcess::ExitStatus status) {
            QImage image;
            if (code == 0 && status == QProcess::NormalExit)
                image.loadFromData(process->readAllStandardOutput(), "PNG");
            finishWith(image);
        });
        QObject::connect(process, &QProcess::errorOccurred, this,
                         [finishWith](QProcess::ProcessError) { finishWith(QImage()); });
        process->start(program, { QStringLiteral("--format=png") });
        return future;
    }

    bool canScan() const override
    {
        return !QStandardPaths::findExecutable(QStringLiteral("scanimage")).isEmpty();
    }

    bool systemColorScheme(bool *dark) const override
    {
        const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
        if (scheme != Qt::ColorScheme::Unknown) {
            *dark = scheme == Qt::ColorScheme::Dark;
            return true;
        }
        if (m_portalKnown) {
            *dark = m_portalDark;
            return true;
        }
        return false;
    }

private slots:
    void portalSettingChanged(const QString &nameSpace, const QString &key,
                              const QDBusVariant &value)
    {
        if (nameSpace != QLatin1String("org.freedesktop.appearance")
            || key != QLatin1String("color-scheme"))
            return;
        bool dark = false;
        if (parseColorScheme(value.variant(), &dark)) {
            m_portalKnown = true;
            m_portalDark = dark;
            emit colorSchemeChanged(dark);
        }
    }

private:
    void readPortalColorScheme()
    {
        QDBusMessage message = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.portal.Desktop"),
            QStringLiteral("/org/freedesktop/portal/desktop"),
            QStringLiteral("org.freedesktop.portal.Settings"),
            QStringLiteral("Read"));
        message << QStringLiteral("org.freedesktop.appearance")
                << QStringLiteral("color-scheme");
        const QDBusMessage reply = QDBusConnection::sessionBus().call(
            message, QDBus::Block, 3000);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
            return;
        bool dark = false;
        if (parseColorScheme(reply.arguments().first(), &dark)) {
            m_portalKnown = true;
            m_portalDark = dark;
        }
    }

    bool m_portalKnown = false;
    bool m_portalDark = false;
};

} // namespace

PlatformServices &PlatformServices::instance()
{
    static PlatformServicesLinux services;
    return services;
}

} // namespace lp

#include "platform_linux.moc"
