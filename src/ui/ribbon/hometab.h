// Home tab: clipboard, image, tools, brushes, shapes, media, size, colours.
#pragma once

#include "ribbon.h"

#include "core/types.h"

#include <QHash>
#include <QList>

class QMenu;
class QToolButton;

namespace lp {

class Actions;
class Editor;

class HomeTab : public RibbonTab {
    Q_OBJECT
public:
    HomeTab(Editor *editor, Actions *actions, QWidget *parent = nullptr);

private:
    void sync();
    QToolButton *toolButton(ToolId id, const QString &iconName, const QString &text,
                            bool big, RibbonGroup *group);
    QToolButton *colorButton(int which, RibbonGroup *group);
    void addPalette(RibbonGroup *group);
    Rgb paletteColor(int index) const;
    QMenu *brushMenu();
    QMenu *shapeMenu();
    QMenu *mediaMenu(bool fill);
    QMenu *sizeMenu();

    Editor *m_editor = nullptr;
    Actions *m_actions = nullptr;
    QHash<int, QToolButton *> m_toolButtons;
    QList<QToolButton *> m_shapeButtons;
    QToolButton *m_color1 = nullptr;
    QToolButton *m_color2 = nullptr;
    QList<QToolButton *> m_paletteButtons;
    QMenu *m_sizeMenu = nullptr;
};

} // namespace lp
