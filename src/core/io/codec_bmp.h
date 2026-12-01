// BMP writer: 24, 8, 4 and 1 bit per pixel.
#pragma once

#include <QImage>
#include <QString>

namespace lp {

bool saveBmp(const QImage &image, const QString &path, int bits,
             double dpiX, double dpiY, QString *error);

} // namespace lp
