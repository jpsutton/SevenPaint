#include "codec_gif.h"

namespace lp {

bool saveGif(const QImage &, const QString &, QString *error)
{
    if (error)
        *error = QStringLiteral("GIF writing is not implemented yet");
    return false;
}

} // namespace lp
