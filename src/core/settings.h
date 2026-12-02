// Persistent settings. Same keys as the GTK build, stored as an INI file.
#pragma once

#include "types.h"

#include <QString>

namespace lp {

class Editor;

struct Settings {
    bool showRulers = false;
    bool showStatus = true;
    bool showGrid = false;
    bool customTitleBar = true;   // draw Paint's own title bar (CSD)
    int bmpWidth = 0;
    int bmpHeight = 0;
    ThemeMode theme = ThemeMode::Auto;
    Rgb custom[NCustomColors];
    int customCount = 0;
    QString fontFamily = QStringLiteral("Carlito");
    int fontSize = 11;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strike = false;

    static QString filePath();
    // linpaint's settings file: the GTK original's, and this fork's before it
    // became SevenPaint. Same format and keys.
    static QString legacyPath();
    // Copies legacyPath() to filePath() when only the legacy file exists, so
    // the settings and recent files carry over. Returns whether it copied.
    static bool migrateLegacy();
};

// Pure INI access. The legacy GTK build used GKeyFile; the value layout is
// identical, including the `;`-separated `Custom=` colour list.
Settings readSettings(const QString &path);
void writeSettings(const Settings &settings, const QString &path);

void loadSettings(Editor &editor, const QString &path = QString());
void saveSettings(const Editor &editor, const QString &path = QString());

} // namespace lp
