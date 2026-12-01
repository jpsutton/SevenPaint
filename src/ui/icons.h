// Procedural icons. No SVG assets: every icon is drawn with QPainter so the
// dark-mode lift and HiDPI scaling stay sharp.
#pragma once

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QString>
#include <QStringList>

namespace lp {

// Every name the legacy icons.c understood, in its original order.
QStringList iconNames();

// Draw on the legacy 16x16 grid, scaled to `size`.
void drawIcon(QPainter &painter, const QString &name, int size, bool dark);

// Cached pixmap; the key is (name, size, dark, dpr).
QPixmap iconPixmap(const QString &name, int size, bool dark, qreal dpr = 1.0);
QString iconCacheKey(const QString &name, int size, bool dark, qreal dpr = 1.0);

// QIcon backed by a QIconEngine with the same pixmap cache.
QIcon icon(const QString &name, int size = 16, bool dark = false);

} // namespace lp
