// Application palette and theme selection.
#pragma once

#include "types.h"

#include <QColor>
#include <QString>
#include <QStringList>

class QApplication;

namespace lp {

struct UiPalette {
    bool dark = false;
    QColor workspace;
    QColor shadow;
    QColor rulerBackground;
    QColor rulerLine;
    QColor rulerText;
    QColor cellBorder;
    QColor cellEmpty;
    QColor cellEmptyBorder;
    QColor highlight;
    QColor foreground;
    QColor accent;
    double shadowAlpha = 0.25;
};

UiPalette uiPalette(ThemeMode mode);
bool systemPrefersDark();
void applyTheme(QApplication &app, ThemeMode mode);

// Bundled fonts (Carlito for text, Selawik for the UI) and the ribbon QSS.
QStringList loadBundledFonts();
QString uiFontFamily();
QString textFontFamily();
QString themeStyleSheet(bool dark);

} // namespace lp
