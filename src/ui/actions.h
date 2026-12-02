// Central command registry. Every ribbon button, menu item and shortcut goes
// through one ActionId so the same command cannot drift between surfaces.
#pragma once

#include <QHash>
#include <QKeySequence>
#include <QObject>
#include <QString>

class QAction;

namespace lp {

enum class ActionId {
    // File
    New, Open, Save, SaveAs, SaveAsPng, SaveAsJpeg, SaveAsBmp24, SaveAsBmp8,
    SaveAsBmp4, SaveAsBmp1, SaveAsGif, SaveAsTiff,
    Print, PageSetup, PrintPreview, Scanner, Email,
    WallpaperFill, WallpaperTile, WallpaperCenter,
    Properties, About, Exit,
    Recent0, Recent1, Recent2, Recent3, Recent4, Recent5, Recent6, Recent7, Recent8,

    // Edit / clipboard
    Undo, Redo, Cut, Copy, Paste, PasteFrom,

    // Image
    SelectRect, SelectFree, SelectAll, InvertSelection, DeleteSelection,
    TransparentSelection, Crop, Resize, RotateRight, RotateLeft, Rotate180,
    FlipHorizontal, FlipVertical, InvertColors,

    // Tools
    ToolPencil, ToolFill, ToolText, ToolEraser, ToolPicker, ToolZoom,
    ToolBrush, ToolShape,
    BrushRegular, BrushCalligraphy1, BrushCalligraphy2, BrushAirbrush, BrushOil,
    BrushCrayon, BrushMarker, BrushNaturalPencil, BrushWatercolor,
    ShapeLine, ShapeCurve, ShapeOval, ShapeRect, ShapeRoundRect, ShapePolygon,
    ShapeTriangle, ShapeRightTriangle, ShapeDiamond, ShapePentagon, ShapeHexagon,
    ShapeRightArrow, ShapeLeftArrow, ShapeUpArrow, ShapeDownArrow, ShapeStar4,
    ShapeStar5, ShapeStar6, ShapeRoundRectCallout, ShapeOvalCallout,
    ShapeCloudCallout, ShapeHeart, ShapeLightning,
    OutlineNone, OutlineSolid, OutlineCrayon, OutlineMarker, OutlineOil,
    OutlineNaturalPencil, OutlineWatercolor,
    FillNone, FillSolid, FillCrayon, FillMarker, FillOil,
    FillNaturalPencil, FillWatercolor,
    SizeSmaller, SizeLarger, SizeGallery,

    // Colours
    Color1, Color2, EditColors,
    Palette0, Palette1, Palette2, Palette3, Palette4, Palette5, Palette6, Palette7,
    Palette8, Palette9, Palette10, Palette11, Palette12, Palette13, Palette14,
    Palette15, Palette16, Palette17, Palette18, Palette19,
    Palette20, Palette21, Palette22, Palette23, Palette24, Palette25, Palette26,
    Palette27, Palette28, Palette29,

    // Text
    Bold, Italic, Underline, StrikeThrough, OpaqueBackground, TransparentBackground,

    // View
    ZoomIn, ZoomOut, Zoom100, ShowRulers, ShowGrid, ShowStatusBar,
    FullScreen, Thumbnail, ThemeAuto, ThemeLight, ThemeDark,

    // Quick access toolbar
    QatSave, QatUndo, QatRedo,

    Count
};

class Actions : public QObject {
    Q_OBJECT
public:
    explicit Actions(QObject *parent = nullptr);
    ~Actions() override;

    QAction *get(ActionId id) const;
    QAction *create(ActionId id, const QString &text,
                    const QKeySequence &shortcut = QKeySequence());
    void add(ActionId id, QAction *action);
    QList<ActionId> ids() const;

private:
    QHash<int, QAction *> m_actions;
};

} // namespace lp
