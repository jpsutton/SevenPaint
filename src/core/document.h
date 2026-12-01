// The bitmap document (CPBDoc / CBitmapObj): image, name, dirtiness, DPI.
#pragma once

#include <QImage>
#include <QRect>
#include <QString>

namespace lp {

struct Document {
    QImage image;
    QString filename;
    bool dirty = false;
    double dpiX = 96.0;
    double dpiY = 96.0;
    bool monochrome = false;

    int width() const { return image.width(); }
    int height() const { return image.height(); }
    QRect rect() const { return image.rect(); }
    bool isNull() const { return image.isNull(); }

    void reset(const QImage &img, const QString &name = QString())
    {
        image = img;
        filename = name;
        dirty = false;
        monochrome = false;
    }
};

} // namespace lp
