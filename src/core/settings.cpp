#include "settings.h"
#include "editor.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace lp {

static const char *kAppDir = "linpaint";

QString Settings::filePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QLatin1Char('/') + QLatin1String(kAppDir) + QStringLiteral("/settings.ini");
}

QString Settings::legacyPath()
{
    return QDir::homePath() + QStringLiteral("/.config/linpaint/settings.ini");
}

void loadSettings(Editor &editor)
{
    QSettings s(Settings::filePath(), QSettings::IniFormat);
    editor.state.showRulers = s.value(QStringLiteral("ShowRulers"), true).toBool();
    editor.state.showStatus = s.value(QStringLiteral("ShowStatusBar"), true).toBool();
    editor.state.showGrid = s.value(QStringLiteral("ShowGrid"), false).toBool();
    editor.state.themeMode = ThemeMode(s.value(QStringLiteral("Theme"), int(ThemeMode::Auto)).toInt());
    editor.state.fontFamily = s.value(QStringLiteral("FontFamily"), QStringLiteral("Carlito")).toString();
    editor.state.fontSize = s.value(QStringLiteral("FontSize"), 11).toInt();
}

void saveSettings(const Editor &editor)
{
    QSettings s(Settings::filePath(), QSettings::IniFormat);
    s.setValue(QStringLiteral("ShowRulers"), editor.state.showRulers);
    s.setValue(QStringLiteral("ShowStatusBar"), editor.state.showStatus);
    s.setValue(QStringLiteral("ShowGrid"), editor.state.showGrid);
    s.setValue(QStringLiteral("Theme"), int(editor.state.themeMode));
    s.setValue(QStringLiteral("FontFamily"), editor.state.fontFamily);
    s.setValue(QStringLiteral("FontSize"), editor.state.fontSize);
    s.sync();
}

} // namespace lp
