// Home tab: Clipboard, Image, Tools, Brushes, Shapes, Size and Colors groups,
// laid out like the Home tab of Paint in Windows 7.
#pragma once

#include "ribbon.h"

#include "core/types.h"

#include <QHash>
#include <QList>

class QFrame;
class QMenu;

namespace lp {

class Actions;
class Editor;

class HomeTab : public RibbonTab {
    Q_OBJECT
public:
    HomeTab(Editor *editor, Actions *actions, QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;

private:
    void refreshThemedIcons();
    void buildClipboard();
    void buildImage();
    void buildTools();
    void buildBrushes();
    void buildShapes();
    void buildSize();
    void buildColors();
    void sync();
    void scrollShapes(int delta);
    Rgb paletteColor(int index) const;
    QMenu *brushMenu();
    QMenu *shapeMenu();
    QMenu *mediaMenu(bool fill);
    QMenu *sizeMenu();
    bool dark() const;

    Editor *m_editor = nullptr;
    Actions *m_actions = nullptr;

    RibbonButton *m_select = nullptr;
    RibbonButton *m_brushes = nullptr;
    RibbonButton *m_outline = nullptr;
    RibbonButton *m_fill = nullptr;
    RibbonButton *m_color1 = nullptr;
    RibbonButton *m_color2 = nullptr;
    QHash<int, RibbonButton *> m_toolButtons;
    QList<RibbonButton *> m_shapeButtons;
    QList<RibbonButton *> m_paletteButtons;
    RibbonButton *m_shapeUp = nullptr;
    RibbonButton *m_shapeDown = nullptr;
    RibbonButton *m_shapeMore = nullptr;
    RibbonButton *m_editColors = nullptr;
    QWidget *m_shapeGrid = nullptr;
    int m_shapeRow = 0;
    QAction *m_transparent = nullptr;
};

} // namespace lp
