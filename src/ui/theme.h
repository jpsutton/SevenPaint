// Application palette and theme selection.
#pragma once

#include "types.h"

#include <QColor>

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

} // namespace lp
