// Persistent settings. Same keys as the GTK build, stored as an INI file.
#pragma once

#include "types.h"

#include <QString>

namespace lp {

class Editor;

struct Settings {
    bool showRulers = true;
    bool showStatus = true;
    bool showGrid = false;
    int bmpWidth = 0;
    int bmpHeight = 0;
    ThemeMode theme = ThemeMode::Auto;
    Rgb custom[NCustomColors];
    int customCount = 0;
    QString fontFamily = QStringLiteral("Carlito");
    int fontSize = 11;

    static QString filePath();
    static QString legacyPath();
};

void loadSettings(Editor &editor);
void saveSettings(const Editor &editor);

} // namespace lp
