#include "settings.h"
#include "editor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>

namespace lp {

static const char *kAppDir = "sevenpaint";

static ThemeMode themeFromString(const QString &value)
{
    const QString v = value.trimmed().toLower();
    if (v == QLatin1String("light") || v == QLatin1String("1"))
        return ThemeMode::Light;
    if (v == QLatin1String("dark") || v == QLatin1String("2"))
        return ThemeMode::Dark;
    return ThemeMode::Auto;
}

static QString themeToString(ThemeMode theme)
{
    switch (theme) {
    case ThemeMode::Light:
        return QStringLiteral("light");
    case ThemeMode::Dark:
        return QStringLiteral("dark");
    case ThemeMode::Auto:
        break;
    }
    return QStringLiteral("auto");
}

// Legacy values are "%06X" of 0xRRGGBB.
static Rgb rgbFromHex(const QString &text, bool *ok)
{
    const uint value = text.trimmed().toUInt(ok, 16);
    return Rgb(((value >> 16) & 255) / 255.0,
               ((value >> 8) & 255) / 255.0,
               (value & 255) / 255.0);
}

static QString rgbToHex(const Rgb &color)
{
    return QStringLiteral("%1").arg(color.toRgb() & 0xFFFFFF, 6, 16, QLatin1Char('0'))
        .toUpper();
}

// QSettings treats ';' as the start of an INI comment, but the legacy
// GKeyFile format uses it as the list separator in `Colors/Custom`. Read and
// write that one value as raw text.
static QString readCustomLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    bool inColors = false;
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(QLatin1Char('['))) {
            inColors = trimmed == QLatin1String("[Colors]");
            continue;
        }
        if (inColors && trimmed.startsWith(QLatin1String("Custom="))) {
            QString value = trimmed.mid(7).trimmed();
            if (value.size() >= 2 && value.startsWith(QLatin1Char('"'))
                && value.endsWith(QLatin1Char('"')))
                value = value.mid(1, value.size() - 2);
            return value;
        }
    }
    return QString();
}

static void writeCustomLine(const QString &path, const QString &value)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    file.close();

    bool inColors = false;
    bool written = false;
    int colorsIndex = -1;
    for (int i = 0; i < lines.size(); ++i) {
        const QString trimmed = lines[i].trimmed();
        if (trimmed.startsWith(QLatin1Char('['))) {
            inColors = trimmed == QLatin1String("[Colors]");
            if (inColors)
                colorsIndex = i;
            continue;
        }
        if (inColors && trimmed.startsWith(QLatin1String("Custom="))) {
            const bool cr = lines[i].endsWith(QLatin1Char('\r'));
            lines[i] = QStringLiteral("Custom=") + value + (cr ? QStringLiteral("\r") : QString());
            written = true;
        }
    }
    if (!written) {
        const QString entry = QStringLiteral("Custom=") + value;
        if (colorsIndex >= 0) {
            const bool cr = lines[colorsIndex].endsWith(QLatin1Char('\r'));
            lines.insert(colorsIndex + 1, entry + (cr ? QStringLiteral("\r") : QString()));
        } else {
            lines << QStringLiteral("[Colors]") << entry;
        }
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return;
    file.write(lines.join(QLatin1Char('\n')).toUtf8());
}

QString Settings::filePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QLatin1Char('/') + QLatin1String(kAppDir) + QStringLiteral("/settings.ini");
}

bool Settings::migrateLegacy()
{
    const QString path = filePath();
    const QString legacy = legacyPath();
    if (QFileInfo::exists(path) || !QFileInfo::exists(legacy))
        return false;
    QDir().mkpath(QFileInfo(path).absolutePath());
    return QFile::copy(legacy, path);
}

QString Settings::legacyPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/linpaint/settings.ini");
}

Settings readSettings(const QString &path)
{
    Settings out;
    QSettings s(path, QSettings::IniFormat);

    s.beginGroup(QStringLiteral("View"));
    out.showRulers = s.value(QStringLiteral("ShowRulers"), out.showRulers).toBool();
    out.showStatus = s.value(QStringLiteral("ShowStatusBar"), out.showStatus).toBool();
    out.showGrid = s.value(QStringLiteral("ShowGrid"), out.showGrid).toBool();
    out.customTitleBar = s.value(QStringLiteral("CustomTitleBar"), out.customTitleBar).toBool();
    out.theme = themeFromString(s.value(QStringLiteral("Theme")).toString());
    const int bmpWidth = s.value(QStringLiteral("BMPWidth"), 0).toInt();
    const int bmpHeight = s.value(QStringLiteral("BMPHeight"), 0).toInt();
    // The original ignores stored sizes above 5000.
    if (bmpWidth > 0 && bmpHeight > 0 && bmpWidth <= 5000 && bmpHeight <= 5000) {
        out.bmpWidth = bmpWidth;
        out.bmpHeight = bmpHeight;
    }
    s.endGroup();

    s.beginGroup(QStringLiteral("Text"));
    out.fontFamily = s.value(QStringLiteral("TypeFaceName"), out.fontFamily).toString();
    const int pointSize = s.value(QStringLiteral("PointSize"), 0).toInt();
    if (pointSize > 0)
        out.fontSize = pointSize;
    out.bold = s.value(QStringLiteral("Bold"), out.bold).toBool();
    out.italic = s.value(QStringLiteral("Italic"), out.italic).toBool();
    out.underline = s.value(QStringLiteral("Underline"), out.underline).toBool();
    out.strike = s.value(QStringLiteral("Strikeout"), out.strike).toBool();
    s.endGroup();

    s.beginGroup(QStringLiteral("Colors"));
    QString customList = readCustomLine(path);
    if (customList.isEmpty())
        customList = s.value(QStringLiteral("Custom")).toString();
    const QStringList parts = customList.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        if (out.customCount >= NCustomColors)
            break;
        if (part.trimmed().isEmpty())
            continue;
        bool ok = false;
        const Rgb color = rgbFromHex(part, &ok);
        if (ok)
            out.custom[out.customCount++] = color;
    }
    s.endGroup();

    return out;
}

void writeSettings(const Settings &settings, const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSettings s(path, QSettings::IniFormat);

    s.beginGroup(QStringLiteral("View"));
    s.setValue(QStringLiteral("ShowRulers"), settings.showRulers);
    s.setValue(QStringLiteral("ShowStatusBar"), settings.showStatus);
    s.setValue(QStringLiteral("ShowGrid"), settings.showGrid);
    s.setValue(QStringLiteral("CustomTitleBar"), settings.customTitleBar);
    s.setValue(QStringLiteral("Theme"), themeToString(settings.theme));
    s.setValue(QStringLiteral("BMPWidth"), settings.bmpWidth);
    s.setValue(QStringLiteral("BMPHeight"), settings.bmpHeight);
    s.endGroup();

    s.beginGroup(QStringLiteral("Text"));
    s.setValue(QStringLiteral("TypeFaceName"), settings.fontFamily);
    s.setValue(QStringLiteral("PointSize"), settings.fontSize);
    s.setValue(QStringLiteral("Bold"), settings.bold);
    s.setValue(QStringLiteral("Italic"), settings.italic);
    s.setValue(QStringLiteral("Underline"), settings.underline);
    s.setValue(QStringLiteral("Strikeout"), settings.strike);
    s.endGroup();

    QStringList custom;
    for (int i = 0; i < settings.customCount && i < NCustomColors; ++i)
        custom.append(rgbToHex(settings.custom[i]));
    s.beginGroup(QStringLiteral("Colors"));
    s.setValue(QStringLiteral("Custom"), custom.join(QLatin1Char(';')));
    s.endGroup();

    s.sync();
    writeCustomLine(path, custom.join(QLatin1Char(';')));
}

void loadSettings(Editor &editor, const QString &path)
{
    const Settings settings = readSettings(path.isEmpty() ? Settings::filePath() : path);
    ToolState &state = editor.state;
    state.showRulers = settings.showRulers;
    state.showStatus = settings.showStatus;
    state.showGrid = settings.showGrid;
    state.customTitleBar = settings.customTitleBar;
    state.themeMode = settings.theme;
    state.bmpWidth = settings.bmpWidth;
    state.bmpHeight = settings.bmpHeight;
    state.fontFamily = settings.fontFamily;
    state.fontSize = settings.fontSize;
    state.bold = settings.bold;
    state.italic = settings.italic;
    state.underline = settings.underline;
    state.strike = settings.strike;
    state.customCount = settings.customCount;
    for (int i = 0; i < settings.customCount; ++i)
        state.custom[i] = settings.custom[i];
}

void saveSettings(const Editor &editor, const QString &path)
{
    const ToolState &state = editor.state;
    Settings settings;
    settings.showRulers = state.showRulers;
    settings.showStatus = state.showStatus;
    settings.showGrid = state.showGrid;
    settings.customTitleBar = state.customTitleBar;
    settings.theme = state.themeMode;
    settings.bmpWidth = state.bmpWidth > 0 ? state.bmpWidth : editor.document.width();
    settings.bmpHeight = state.bmpHeight > 0 ? state.bmpHeight : editor.document.height();
    settings.fontFamily = state.fontFamily;
    settings.fontSize = state.fontSize;
    settings.bold = state.bold;
    settings.italic = state.italic;
    settings.underline = state.underline;
    settings.strike = state.strike;
    settings.customCount = state.customCount;
    for (int i = 0; i < state.customCount; ++i)
        settings.custom[i] = state.custom[i];
    writeSettings(settings, path.isEmpty() ? Settings::filePath() : path);
}

} // namespace lp
