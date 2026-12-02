// GIF89a writer.
#pragma once

#include <QImage>
#include <QString>

namespace lp {

bool saveGif(const QImage &image, const QString &path, QString *error);

} // namespace lp
