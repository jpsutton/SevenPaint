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
    if (ext == "svg")
        return QStringLiteral("svg");
    return QStringLiteral("png");
}

QStringList supportedSaveFormats()
{
    return { "png", "jpeg", "bmp24", "bmp8", "bmp4", "bmp1", "gif", "tiff", "ico" };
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
    const int dmX = loaded.dotsPerMeterX();
    const int dmY = loaded.dotsPerMeterY();
    if (dpiX)
        *dpiX = dmX > 0 ? dmX * 0.0254 : 96.0;
    if (dpiY)
        *dpiY = dmY > 0 ? dmY * 0.0254 : 96.0;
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
