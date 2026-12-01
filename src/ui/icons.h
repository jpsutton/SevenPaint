// Procedural icons. No SVG assets: every icon is drawn with QPainter so the
// dark-mode lift and HiDPI scaling stay sharp.
#pragma once

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QString>

namespace lp {

void drawIcon(QPainter &painter, const QString &name, int size, bool dark);
QIcon icon(const QString &name, int size = 16, bool dark = false);
QPixmap iconPixmap(const QString &name, int size, bool dark, qreal dpr = 1.0);

} // namespace lp
