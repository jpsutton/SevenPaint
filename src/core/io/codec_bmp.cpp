#include "codec_bmp.h"

#include <QImageWriter>

namespace lp {

bool saveBmp(const QImage &image, const QString &path, int bits, QString *error)
{
    Q_UNUSED(bits);
    QImageWriter writer(path, QByteArrayLiteral("bmp"));
    if (!writer.write(image)) {
        if (error)
            *error = writer.errorString();
        return false;
    }
    return true;
}

} // namespace lp
