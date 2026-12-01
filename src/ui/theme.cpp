#include "theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>

namespace lp {

bool systemPrefersDark()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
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

    const QString common = QStringLiteral(
        "QLabel#ribbonGroupCaption { font-size: 0.85em; }");
    const QString light = QStringLiteral(
        "QTabWidget::pane { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFFFFF, stop:1 #E8EFF8); }"
        "QLabel#ribbonGroupCaption { color: #3B4F6B; }"
        "QToolButton:checked { background: #FCE4A8; }"
        "QStatusBar { background: #DCE6F4; border-top: 1px solid #A8B8D0; }");
    const QString dark = QStringLiteral(
        "QTabWidget::pane { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #383D45, stop:1 #2E3238); }"
        "QLabel#ribbonGroupCaption { color: #9FB0C8; }"
        "QToolButton:checked { background: #5C4B1E; }"
        "QStatusBar { background: #262A30; border-top: 1px solid #454B55; }");
    app.setStyleSheet(common + (ui.dark ? dark : light));

    if (mode == ThemeMode::Light || mode == ThemeMode::Dark)
        QGuiApplication::styleHints()->setColorScheme(
            mode == ThemeMode::Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
}

} // namespace lp
