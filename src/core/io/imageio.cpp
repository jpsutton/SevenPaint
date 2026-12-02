#include "imageio.h"

#include "codec_bmp.h"
#include "codec_gif.h"

#include <QFileInfo>
#include <QImageReader>
#include <QPainter>

#include <cmath>
#include <QImageWriter>

namespace lp {

QString formatFromPath(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == "jpg" || ext == "jpeg" || ext == "jpe" || ext == "jfif")
        return QStringLiteral("jpeg");
    if (ext == "bmp" || ext == "dib")
        return QStringLiteral("bmp24");
    if (ext == "gif")
        return QStringLiteral("gif");
    if (ext == "tif" || ext == "tiff")
        return QStringLiteral("tiff");
    if (ext == "ico")
        return QStringLiteral("ico");
    return QStringLiteral("png");
}

static bool qtWriterSupports(const QString &format)
{
    const QList<QByteArray> formats = QImageWriter::supportedImageFormats();
    return formats.contains(format.toLatin1())
        || (format == "jpeg" && formats.contains(QByteArrayLiteral("jpg")));
}

QStringList supportedSaveFormats()
{
    // The BMP variants and GIF use our own writers. The rest depend on the
    // image format plugins that are deployed at run time.
    QStringList formats { "bmp24", "bmp8", "bmp4", "bmp1", "gif" };
    if (qtWriterSupports(QStringLiteral("png")))
        formats.prepend(QStringLiteral("png"));
    if (qtWriterSupports(QStringLiteral("jpeg")))
        formats.insert(1, QStringLiteral("jpeg"));
    if (qtWriterSupports(QStringLiteral("tiff")))
        formats.append(QStringLiteral("tiff"));
    if (qtWriterSupports(QStringLiteral("ico")))
        formats.append(QStringLiteral("ico"));
    return formats;
}

bool loadImage(const QString &path, QImage *image, double *dpiX, double *dpiY,
               QString *error)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage loaded = reader.read();
    if (loaded.isNull()) {
        if (error)
            *error = reader.errorString();
        return false;
    }
    QImage flattened(loaded.size(), QImage::Format_ARGB32_Premultiplied);
    flattened.fill(Qt::white);
    QPainter p(&flattened);
    p.drawImage(0, 0, loaded);
    p.end();
    *image = flattened;
    // A file without a resolution gets Qt's default, which depends on the
    // platform and on whether a GUI is running (72 or 96 dpi, or the screen's).
    // Paint treats it as 96 dpi; so do we, the same everywhere.
    const QImage blank(1, 1, QImage::Format_ARGB32_Premultiplied);
    auto dpiOf = [](int dotsPerMeter, int defaultDotsPerMeter) {
        return dotsPerMeter > 0 && dotsPerMeter != defaultDotsPerMeter ? dotsPerMeter * 0.0254 : 96.0;
    };
    if (dpiX)
        *dpiX = dpiOf(loaded.dotsPerMeterX(), blank.dotsPerMeterX());
    if (dpiY)
        *dpiY = dpiOf(loaded.dotsPerMeterY(), blank.dotsPerMeterY());
    return true;
}

bool saveImage(const QImage &image, const QString &path, const QString &format,
               double dpiX, double dpiY, QString *error)
{
    if (format == "bmp24")
        return saveBmp(image, path, 24, dpiX, dpiY, error);
    if (format == "bmp8")
        return saveBmp(image, path, 8, dpiX, dpiY, error);
    if (format == "bmp4")
        return saveBmp(image, path, 4, dpiX, dpiY, error);
    if (format == "bmp1")
        return saveBmp(image, path, 1, dpiX, dpiY, error);
    if (format == "gif")
        return saveGif(image, path, error);

    if (!qtWriterSupports(format)) {
        if (error)
            *error = QStringLiteral("unsupported image format: %1").arg(format);
        return false;
    }

    QImage out = image;
    out.setDotsPerMeterX(int(std::lround(dpiX / 0.0254)));
    out.setDotsPerMeterY(int(std::lround(dpiY / 0.0254)));
    const QByteArray fmt = format == "jpeg" ? QByteArrayLiteral("jpeg") : format.toLatin1();
    QImageWriter writer(path, fmt);
    if (format == "jpeg")
        writer.setQuality(95);
    if (!writer.write(out)) {
        if (error)
            *error = writer.errorString();
        return false;
    }
    return true;
}

} // namespace lp
