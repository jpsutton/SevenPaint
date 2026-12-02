// Image loading and saving.
#pragma once

#include <QImage>
#include <QString>
#include <QStringList>

namespace lp {

QString formatFromPath(const QString &path);
QStringList supportedSaveFormats();

bool loadImage(const QString &path, QImage *image, double *dpiX, double *dpiY,
               QString *error);
bool saveImage(const QImage &image, const QString &path, const QString &format,
               double dpiX, double dpiY, QString *error);

} // namespace lp
