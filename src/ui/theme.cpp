#include "theme.h"
#include "platform/platform.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QEvent>
#include <QFontDatabase>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>
#include <QWidget>

// resources.qrc is compiled into the static UI library, so its initialiser is
// only pulled in when something references it.
static void initSevenPaintResources()
{
    Q_INIT_RESOURCE(resources);
}

namespace lp {

namespace {

ThemeMode s_mode = ThemeMode::Auto;

QStringList s_fontFamilies;

void watchColorScheme(QApplication &app)
{
    static bool connected = false;
    if (connected)
        return;
    connected = true;

    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &app,
                     [&app](Qt::ColorScheme) {
                         if (s_mode == ThemeMode::Auto)
                             applyTheme(app, ThemeMode::Auto);
                     });
    QObject::connect(&PlatformServices::instance(), &PlatformServices::colorSchemeChanged, &app,
                     [&app](bool) {
                         if (s_mode == ThemeMode::Auto)
                             applyTheme(app, ThemeMode::Auto);
                     });
}

// Widget classes the platform theme can give their own font (Qt fills a
// per-class font table from QPlatformTheme::font()). Plasma's theme fills them
// from kdeglobals, so without overriding them the ribbon, labels and status bar
// would use the desktop font (often 10-11 pt) instead of Paint's 9 pt.
constexpr const char *kThemedFontClasses[] = {
    "QMenu",          "QMenuBar",        "QMenuItem",         "QMessageBox",
    "QLabel",         "QTipLabel",       "QStatusBar",        "QMdiSubWindowTitleBar",
    "QDockWidgetTitle", "QPushButton",   "QCheckBox",         "QRadioButton",
    "QToolButton",    "QAbstractItemView", "QListView",       "QHeaderView",
    "QListBox",       "QComboMenuItem",  "QComboLineEdit",    "QSmallFont",
    "QMiniFont",      "QAbstractButton", "QTabBar",           "QComboBox",
    "QLineEdit",      "QAbstractSpinBox", "QGroupBox",
};

QFont paintUiFont()
{
    // Paint uses Segoe UI 9 pt; QFont(family) alone would default to 12 pt.
    return QFont(uiFontFamily(), 9);
}

void applyUiFont()
{
    const QFont font = paintUiFont();
    QApplication::setFont(font);
    for (const char *cls : kThemedFontClasses) {
        if (QApplication::font(cls) != font)
            QApplication::setFont(font, cls);
    }
}

// A platform theme change (e.g. the desktop font changed) rebuilds Qt's
// per-class font table, dropping the overrides above; put them back.
class ThemeFontGuard : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ThemeChange && watched->isWidgetType()
            && static_cast<QWidget *>(watched)->isWindow()
            && QApplication::font("QToolButton") != paintUiFont())
            applyUiFont();
        return QObject::eventFilter(watched, event);
    }
};

void guardUiFont(QApplication &app)
{
    static bool installed = false;
    if (installed)
        return;
    installed = true;
    app.installEventFilter(new ThemeFontGuard(&app));
}

QString firstFamilyContaining(const QString &needle)
{
    for (const QString &family : loadBundledFonts()) {
        if (family.contains(needle, Qt::CaseInsensitive))
            return family;
    }
    return {};
}

} // namespace

QStringList loadBundledFonts()
{
    initSevenPaintResources();
    if (!s_fontFamilies.isEmpty())
        return s_fontFamilies;

    static const char *const files[] = {
        ":/fonts/Carlito-Regular.ttf",  ":/fonts/Carlito-Bold.ttf",
        ":/fonts/Carlito-Italic.ttf",   ":/fonts/Carlito-BoldItalic.ttf",
        ":/fonts/Selawik-Regular.ttf",  ":/fonts/Selawik-Bold.ttf",
        ":/fonts/Selawik-Light.ttf",    ":/fonts/Selawik-Semibold.ttf",
        ":/fonts/Selawik-Semilight.ttf",
    };
    for (const char *file : files) {
        const int id = QFontDatabase::addApplicationFont(QString::fromLatin1(file));
        if (id < 0)
            continue;
        for (const QString &family : QFontDatabase::applicationFontFamilies(id)) {
            if (!s_fontFamilies.contains(family))
                s_fontFamilies.append(family);
        }
    }
    return s_fontFamilies;
}

QString uiFontFamily()
{
    // Paint's own UI font when the system has it; Selawik (bundled) is its
    // metric-compatible stand-in.
    static const bool hasSegoe = QFontDatabase::hasFamily(QStringLiteral("Segoe UI"));
    if (hasSegoe)
        return QStringLiteral("Segoe UI");
    const QString family = firstFamilyContaining(QStringLiteral("Selawik"));
    return family.isEmpty() ? QStringLiteral("Sans Serif") : family;
}

QString textFontFamily()
{
    const QString family = firstFamilyContaining(QStringLiteral("Carlito"));
    return family.isEmpty() ? QStringLiteral("Serif") : family;
}

QString themeStyleSheet(bool dark)
{
    initSevenPaintResources();
    QFile file(dark ? QStringLiteral(":/qss/dark.qss") : QStringLiteral(":/qss/light.qss"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(file.readAll());
}

bool systemPrefersDark()
{
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme == Qt::ColorScheme::Dark)
        return true;
    if (scheme == Qt::ColorScheme::Light)
        return false;

    // Qt could not tell (common on Linux): ask the settings portal.
    bool dark = false;
    if (PlatformServices::instance().systemColorScheme(&dark))
        return dark;
    return false;
}

UiPalette uiPalette(ThemeMode mode)
{
    const bool dark = mode == ThemeMode::Dark || (mode == ThemeMode::Auto && systemPrefersDark());
    UiPalette p;
    p.dark = dark;
    if (!dark) {
        p.workspace = QColor::fromRgb(0xC9D3E2);     // Win7 Paint's workspace blue-grey
        p.shadow = QColor::fromRgb(0x73859E);
        p.shadowAlpha = 0.35;
        p.rulerBackground = QColor::fromRgb(0xF5F7FC);
        p.rulerLine = QColor::fromRgb(0x99A8BF);
        p.rulerText = QColor::fromRgb(0x40404D);
        p.cellBorder = QColor::fromRgb(0x8C99A6);
        p.cellEmpty = QColor::fromRgb(0xFAFAFA);
        p.cellEmptyBorder = QColor::fromRgb(0xCCD1D9);
        p.highlight = QColor::fromRgb(0xFAD980);
        p.foreground = QColor::fromRgb(0x1A1A1A);
        p.accent = QColor::fromRgb(0x1F4D99);
    } else {
        p.workspace = QColor::fromRgb(0x1E2228);
        p.shadow = QColor::fromRgb(0x000000);
        p.shadowAlpha = 0.55;
        p.rulerBackground = QColor::fromRgb(0x2B2F36);
        p.rulerLine = QColor::fromRgb(0x5A6270);
        p.rulerText = QColor::fromRgb(0xC8CED6);
        p.cellBorder = QColor::fromRgb(0x6A7380);
        p.cellEmpty = QColor::fromRgb(0x353A42);
        p.cellEmptyBorder = QColor::fromRgb(0x4A505A);
        p.highlight = QColor::fromRgb(0x7A6225);
        p.foreground = QColor::fromRgb(0xE6E9EE);
        p.accent = QColor::fromRgb(0x8CB4F0);
    }
    return p;
}

void applyTheme(QApplication &app, ThemeMode mode)
{
    s_mode = mode;
    loadBundledFonts();
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    const UiPalette ui = uiPalette(mode);
    QPalette palette;
    if (ui.dark) {
        palette.setColor(QPalette::Window, QColor(0x2B, 0x2B, 0x2B));
        palette.setColor(QPalette::WindowText, QColor(0xE8, 0xE8, 0xE8));
        palette.setColor(QPalette::Base, QColor(0x1F, 0x1F, 0x1F));
        palette.setColor(QPalette::AlternateBase, QColor(0x33, 0x33, 0x33));
        palette.setColor(QPalette::Text, QColor(0xE8, 0xE8, 0xE8));
        palette.setColor(QPalette::Button, QColor(0x35, 0x35, 0x35));
        palette.setColor(QPalette::ButtonText, QColor(0xE8, 0xE8, 0xE8));
        palette.setColor(QPalette::Highlight, ui.highlight);
        palette.setColor(QPalette::HighlightedText, Qt::white);
        palette.setColor(QPalette::ToolTipBase, QColor(0x3A, 0x3A, 0x3A));
        palette.setColor(QPalette::ToolTipText, QColor(0xE8, 0xE8, 0xE8));
    } else {
        palette.setColor(QPalette::Window, QColor(0xF3, 0xF3, 0xF3));
        palette.setColor(QPalette::WindowText, QColor(0x10, 0x10, 0x10));
        palette.setColor(QPalette::Base, Qt::white);
        palette.setColor(QPalette::AlternateBase, QColor(0xEE, 0xEE, 0xEE));
        palette.setColor(QPalette::Text, QColor(0x10, 0x10, 0x10));
        palette.setColor(QPalette::Button, QColor(0xEC, 0xEC, 0xEC));
        palette.setColor(QPalette::ButtonText, QColor(0x10, 0x10, 0x10));
        palette.setColor(QPalette::Highlight, ui.highlight);
        palette.setColor(QPalette::HighlightedText, Qt::white);
        palette.setColor(QPalette::ToolTipBase, Qt::white);
        palette.setColor(QPalette::ToolTipText, Qt::black);
    }
    app.setPalette(palette);
    app.setStyleSheet(themeStyleSheet(ui.dark));
    // After setStyle(): changing the style rebuilds Qt's per-class font table.
    applyUiFont();
    guardUiFont(app);

    if (mode == ThemeMode::Light || mode == ThemeMode::Dark)
        QGuiApplication::styleHints()->setColorScheme(
            mode == ThemeMode::Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);

    watchColorScheme(app);
}

} // namespace lp
