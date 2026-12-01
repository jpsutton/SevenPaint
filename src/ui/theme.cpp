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
    p.workspace = dark ? QColor(0x30, 0x30, 0x30) : QColor(0x80, 0x80, 0x80);
    p.shadow = QColor(0, 0, 0);
    p.rulerBackground = dark ? QColor(0x3A, 0x3A, 0x3A) : QColor(0xF0, 0xF0, 0xF0);
    p.rulerLine = dark ? QColor(0x90, 0x90, 0x90) : QColor(0x60, 0x60, 0x60);
    p.rulerText = dark ? QColor(0xD0, 0xD0, 0xD0) : QColor(0x20, 0x20, 0x20);
    p.cellBorder = dark ? QColor(0x4A, 0x4A, 0x4A) : QColor(0xC8, 0xC8, 0xC8);
    p.cellEmpty = dark ? QColor(0x25, 0x25, 0x25) : QColor(0xFF, 0xFF, 0xFF);
    p.cellEmptyBorder = dark ? QColor(0x55, 0x55, 0x55) : QColor(0xA0, 0xA0, 0xA0);
    p.highlight = dark ? QColor(0x2D, 0x7D, 0xD2) : QColor(0x33, 0x99, 0xFF);
    p.foreground = dark ? QColor(0xE8, 0xE8, 0xE8) : QColor(0x10, 0x10, 0x10);
    p.accent = QColor(0x1E, 0x5B, 0xB8);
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

    if (mode == ThemeMode::Light || mode == ThemeMode::Dark)
        QGuiApplication::styleHints()->setColorScheme(
            mode == ThemeMode::Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
}

} // namespace lp
