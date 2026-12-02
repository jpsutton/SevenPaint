#include "convert.h"

#include "imageio.h"

#include <QImage>

#include <cstdio>

namespace lp {

bool convertImage(const QString &input, const QString &output,
                  const QString &format, QString *error)
{
    QImage image;
    double dpiX = 96, dpiY = 96;
    if (!loadImage(input, &image, &dpiX, &dpiY, error))
        return false;
    return saveImage(image, output, format, dpiX, dpiY, error);
}

int runConvert(int argc, char **argv)
{
    if (argc < 4)
        return 2;
    const QString out = QString::fromLocal8Bit(argv[3]);
    const QString fmt = argc >= 5 ? QString::fromLocal8Bit(argv[4]) : formatFromPath(out);
    QString error;
    if (!convertImage(QString::fromLocal8Bit(argv[2]), out, fmt, &error)) {
        std::fprintf(stderr, "sevenpaint: %s\n",
                     qPrintable(error.isEmpty() ? QStringLiteral("failed") : error));
        return 1;
    }
    return 0;
}

} // namespace lp
