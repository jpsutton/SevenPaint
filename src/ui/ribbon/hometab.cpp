#include "hometab.h"

#include "actions.h"
#include "core/brush/media.h"
#include "core/editor.h"
#include "core/palette.h"
#include "core/shapes/shapepath.h"
#include "core/shapes/shapetable.h"
#include "core/tools/toolmanager.h"
#include "dialogs/editcolors.h"
#include "icons.h"

#include <QAction>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QWidgetAction>

#include <algorithm>
#include <cmath>

namespace lp {

namespace {

constexpr int kShapeColumns = 7;
constexpr int kShapeRows = 3;
constexpr int kShapeCell = 20;

// Colour swatch as drawn by the original: grey frame, white inner frame,
// then the colour. Empty custom slots are plain white.
QPixmap swatchPixmap(const QColor &color, int size, bool dark)
{
    const qreal dpr = 2.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    const QRectF outer(0.5, 0.5, size - 1, size - 1);
    p.setPen(dark ? QColor(0x7A, 0x80, 0x8A) : QColor(0xA0, 0xA0, 0xA0));
    p.setBrush(color.alpha() == 0 ? QColor(Qt::transparent) : QColor(Qt::white));
    p.drawRect(outer);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRect(QRectF(2, 2, size - 4, size - 4));
    return pm;
}

QIcon shapeIcon(ShapeKind kind, int size, bool dark)
{
    const qreal dpr = 2.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(dark ? QColor(0xA9, 0xC4, 0xEC) : QColor(0x1F, 0x3D, 0x72), 1.0,
                  Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    const double lo = 2.5;
    const double hi = size - 2.5;
    QPainterPath path;
    switch (kind) {
    case ShapeKind::Line:
        path.moveTo(lo, hi);
        path.lineTo(hi, lo);
        break;
    case ShapeKind::Curve:
        path.moveTo(lo, hi - 2);
        path.cubicTo(lo + 4, lo - 3, hi - 4, hi + 3, hi, lo + 2);
        break;
    case ShapeKind::Polygon:
        path.moveTo(lo + 2, lo + 1);
        path.lineTo(hi - 3, lo + 3);
        path.lineTo(hi, hi - 4);
        path.lineTo(lo + 5, hi);
        path.lineTo(lo, hi - 6);
        path.closeSubpath();
        break;
    case ShapeKind::RoundRect:
        path.addRoundedRect(QRectF(lo, lo + 2, hi - lo, hi - lo - 4), 3, 3);
        break;
    case ShapeKind::Rect:
        path.addRect(QRectF(lo, lo + 2, hi - lo, hi - lo - 4));
        break;
    case ShapeKind::Oval:
        path.addEllipse(QRectF(lo, lo + 2, hi - lo, hi - lo - 4));
        break;
    default:
        path = shapePath(kind, QPointF(lo, lo), QPointF(hi, hi));
        break;
    }
    p.drawPath(path);
    return QIcon(pm);
}

// "Edit colors": a framed colour spectrum, hue across and shade downwards.
QIcon spectrumIcon(bool dark)
{
    const int size = 28;
    const qreal dpr = 2.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    const QRectF inner(2, 2, size - 4, size - 4);
    QLinearGradient hue(inner.topLeft(), inner.topRight());
    for (int i = 0; i <= 6; ++i)
        hue.setColorAt(i / 6.0, QColor::fromHsvF(i / 6.0 >= 1.0 ? 0.0 : i / 6.0, 1.0, 1.0));
    p.fillRect(inner, hue);
    QLinearGradient shade(inner.topLeft(), inner.bottomLeft());
    shade.setColorAt(0, QColor(255, 255, 255, 140));
    shade.setColorAt(0.45, QColor(255, 255, 255, 0));
    shade.setColorAt(1, QColor(0, 0, 0, 150));
    p.fillRect(inner, shade);
    p.setPen(dark ? QColor(0x7A, 0x80, 0x8A) : QColor(0x8C, 0x8C, 0x8C));
    p.drawRect(QRectF(0.5, 0.5, size - 1, size - 1));
    return QIcon(pm);
}

QIcon arrowIcon(int which, bool dark)
{
    // 0 = up, 1 = down, 2 = "more" (bar above a down arrow)
    const qreal dpr = 2.0;
    QPixmap pm(QSize(9, 9) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor c = dark ? QColor(0xC8, 0xCE, 0xD6) : QColor(0x44, 0x4E, 0x5C);
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    QPainterPath a;
    if (which == 0) {
        a.moveTo(1.5, 6);
        a.lineTo(7.5, 6);
        a.lineTo(4.5, 3);
    } else {
        a.moveTo(1.5, which == 2 ? 4.5 : 3.5);
        a.lineTo(7.5, which == 2 ? 4.5 : 3.5);
        a.lineTo(4.5, which == 2 ? 7.5 : 6.5);
    }
    a.closeSubpath();
    p.drawPath(a);
    if (which == 2)
        p.fillRect(QRectF(1.5, 2, 6, 1), c);
    return QIcon(pm);
}

QVBoxLayout *column(QWidget *a, QWidget *b = nullptr, QWidget *c = nullptr)
{
    auto *layout = new QVBoxLayout;
    layout->setContentsMargins(0, 1, 0, 0);
    layout->setSpacing(0);
    for (QWidget *w : { a, b, c }) {
        if (w)
            layout->addWidget(w, 0, Qt::AlignLeft);
    }
    layout->addStretch(1);
    return layout;
}

} // namespace

HomeTab::HomeTab(Editor *editor, Actions *actions, QWidget *parent)
    : RibbonTab(QStringLiteral("Home"), parent)
    , m_editor(editor)
    , m_actions(actions)
{
    buildClipboard();
    buildImage();
    buildTools();
    buildBrushes();
    buildShapes();
    buildSize();
    buildColors();

    connect(m_editor, &Editor::uiStateChanged, this, &HomeTab::sync);
    connect(m_editor, &Editor::imageChanged, this, &HomeTab::sync);
    sync();
}

void HomeTab::changeEvent(QEvent *event)
{
    RibbonTab::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        refreshThemedIcons();
}

// Pixmap-based icons (shapes, gallery arrows, swatches) bake in their colours,
// so rebuild them when the theme switches between light and dark.
void HomeTab::refreshThemedIcons()
{
    const bool isDark = dark();
    for (int i = 0; i < m_shapeButtons.size(); ++i)
        m_shapeButtons[i]->setIcon(shapeIcon(ShapeKind(i), 16, isDark));
    if (m_shapeUp)
        m_shapeUp->setIcon(arrowIcon(0, isDark));
    if (m_shapeDown)
        m_shapeDown->setIcon(arrowIcon(1, isDark));
    if (m_shapeMore)
        m_shapeMore->setIcon(arrowIcon(2, isDark));
    if (m_editColors)
        m_editColors->setIcon(spectrumIcon(isDark));
    if (m_select)
        sync();
}

bool HomeTab::dark() const
{
    return palette().color(QPalette::Window).lightness() < 128;
}

void HomeTab::buildClipboard()
{
    RibbonGroup *group = addGroup(QStringLiteral("Clipboard"));

    RibbonButton *paste = bigButton(QStringLiteral("Paste"), group);
    paste->setDefaultAction(m_actions->get(ActionId::Paste));
    paste->setIcon(icon(QStringLiteral("paste"), 32, dark()));
    auto *pasteMenu = new QMenu(paste);
    pasteMenu->addAction(m_actions->get(ActionId::Paste));
    pasteMenu->addAction(m_actions->get(ActionId::PasteFrom));
    paste->setSplitMenu(pasteMenu);
    group->addWidget(paste);

    RibbonButton *cut = smallButton(QStringLiteral("Cut"), group);
    cut->setDefaultAction(m_actions->get(ActionId::Cut));
    RibbonButton *copy = smallButton(QStringLiteral("Copy"), group);
    copy->setDefaultAction(m_actions->get(ActionId::Copy));
    group->addLayout(column(cut, copy));
}

void HomeTab::buildImage()
{
    RibbonGroup *group = addGroup(QStringLiteral("Image"));

    m_select = bigButton(QStringLiteral("Select"), group);
    m_select->setIcon(icon(QStringLiteral("select"), 32, dark()));
    m_select->setCheckable(true);
    connect(m_select, &QToolButton::clicked, this, [this] {
        const ToolId current = m_editor->state.tool;
        m_editor->tools().select(current == ToolId::SelectFree ? ToolId::SelectFree
                                                               : ToolId::SelectRect);
        sync();
    });
    auto *selectMenu = new QMenu(m_select);
    selectMenu->addSection(QStringLiteral("Selection shapes"));
    selectMenu->addAction(m_actions->get(ActionId::SelectRect));
    selectMenu->addAction(m_actions->get(ActionId::SelectFree));
    selectMenu->addSection(QStringLiteral("Selection options"));
    selectMenu->addAction(m_actions->get(ActionId::SelectAll));
    selectMenu->addAction(m_actions->get(ActionId::InvertSelection));
    selectMenu->addAction(m_actions->get(ActionId::DeleteSelection));
    m_transparent = selectMenu->addAction(QStringLiteral("Transparent selection"));
    m_transparent->setCheckable(true);
    connect(m_transparent, &QAction::toggled, this, [this](bool on) {
        m_editor->state.transparentSelection = on;
        m_editor->notifyUiState();
    });
    m_select->setSplitMenu(selectMenu);
    group->addWidget(m_select);

    RibbonButton *crop = smallButton(QStringLiteral("Crop"), group);
    crop->setDefaultAction(m_actions->get(ActionId::Crop));
    RibbonButton *resize = smallButton(QStringLiteral("Resize"), group);
    resize->setDefaultAction(m_actions->get(ActionId::Resize));
    RibbonButton *rotate = smallButton(QStringLiteral("Rotate"), group);
    rotate->setIcon(icon(QStringLiteral("rotate"), 16, dark()));
    auto *rotateMenu = new QMenu(rotate);
    rotateMenu->addAction(m_actions->get(ActionId::RotateRight));
    rotateMenu->addAction(m_actions->get(ActionId::RotateLeft));
    rotateMenu->addAction(m_actions->get(ActionId::Rotate180));
    rotateMenu->addAction(m_actions->get(ActionId::FlipVertical));
    rotateMenu->addAction(m_actions->get(ActionId::FlipHorizontal));
    rotate->setDropDownMenu(rotateMenu);
    group->addLayout(column(crop, resize, rotate));
}

void HomeTab::buildTools()
{
    RibbonGroup *group = addGroup(QStringLiteral("Tools"));
    auto *grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(1);
    grid->setVerticalSpacing(3);
    struct ToolDef {
        ToolId id;
        const char *iconName;
        const char *tip;
    };
    const ToolDef tools[] = {
        { ToolId::Pencil, "pencil", "Pencil" },
        { ToolId::Fill, "fill", "Fill with color" },
        { ToolId::Text, "text", "Text" },
        { ToolId::Eraser, "eraser", "Eraser" },
        { ToolId::Picker, "picker", "Color picker" },
        { ToolId::Zoom, "zoom", "Magnifier" },
    };
    for (int i = 0; i < 6; ++i) {
        const ToolDef &def = tools[i];
        RibbonButton *button = iconButton(QString::fromLatin1(def.tip), group);
        button->setIcon(icon(QString::fromLatin1(def.iconName), 16, dark()));
        button->setCheckable(true);
        button->setFixedSize(23, 22);
        const ToolId id = def.id;
        connect(button, &QToolButton::clicked, this, [this, id] {
            m_editor->tools().select(id);
            sync();
        });
        grid->addWidget(button, i / 3, i % 3);
        m_toolButtons.insert(int(id), button);
    }
    auto *wrap = new QVBoxLayout;
    wrap->setContentsMargins(2, 0, 2, 0);
    wrap->addStretch(1);
    wrap->addLayout(grid);
    wrap->addStretch(1);
    group->addLayout(wrap);
}

void HomeTab::buildBrushes()
{
    RibbonGroup *group = addGroup(QString());
    m_brushes = bigButton(QStringLiteral("Brushes"), group);
    m_brushes->setIcon(icon(QStringLiteral("brushes"), 32, dark()));
    m_brushes->setCheckable(true);
    m_brushes->setSplitMenu(brushMenu());
    connect(m_brushes, &QToolButton::clicked, this, [this] {
        m_editor->tools().select(ToolId::Brush);
        sync();
    });
    group->addWidget(m_brushes);
}

void HomeTab::buildShapes()
{
    RibbonGroup *group = addGroup(QStringLiteral("Shapes"));

    // Gallery: 7 x 3 visible cells in a white box with a scroll column.
    auto *gallery = new QFrame(group);
    gallery->setObjectName(QStringLiteral("shapeGallery"));
    gallery->setFrameShape(QFrame::NoFrame);
    auto *galleryLayout = new QHBoxLayout(gallery);
    galleryLayout->setContentsMargins(1, 1, 1, 1);
    galleryLayout->setSpacing(0);

    m_shapeGrid = new QWidget(gallery);
    m_shapeGrid->setFixedSize(kShapeColumns * kShapeCell + 2, kShapeRows * kShapeCell + 2);
    for (int i = 0; i < shapeCount; ++i) {
        const auto kind = ShapeKind(i);
        RibbonButton *button = iconButton(QString::fromLatin1(shapeName(kind)), m_shapeGrid);
        button->setIcon(shapeIcon(kind, 16, dark()));
        button->setCheckable(true);
        button->setFixedSize(kShapeCell, kShapeCell);
        connect(button, &QToolButton::clicked, this, [this, kind] {
            m_editor->state.shapeKind = kind;
            m_editor->tools().select(ToolId::Shape);
            m_editor->tools().settingsChanged();
            m_editor->notifyUiState();
            sync();
        });
        m_shapeButtons.append(button);
    }
    galleryLayout->addWidget(m_shapeGrid);

    auto *scroll = new QVBoxLayout;
    scroll->setContentsMargins(0, 0, 0, 0);
    scroll->setSpacing(0);
    m_shapeUp = iconButton(QStringLiteral("Previous row"), gallery);
    m_shapeUp->setIcon(arrowIcon(0, dark()));
    m_shapeUp->setIconSize(QSize(9, 9));
    m_shapeUp->setFixedSize(14, 21);
    connect(m_shapeUp, &QToolButton::clicked, this, [this] { scrollShapes(-1); });
    m_shapeDown = iconButton(QStringLiteral("Next row"), gallery);
    m_shapeDown->setIcon(arrowIcon(1, dark()));
    m_shapeDown->setIconSize(QSize(9, 9));
    m_shapeDown->setFixedSize(14, 21);
    connect(m_shapeDown, &QToolButton::clicked, this, [this] { scrollShapes(1); });
    RibbonButton *more = iconButton(QStringLiteral("More shapes"), gallery);
    m_shapeMore = more;
    more->setIcon(arrowIcon(2, dark()));
    more->setIconSize(QSize(9, 9));
    more->setFixedSize(14, 21);
    QMenu *all = shapeMenu();
    connect(more, &QToolButton::clicked, this, [more, all] {
        all->exec(more->mapToGlobal(QPoint(more->width() - all->sizeHint().width(), 0)));
    });
    scroll->addWidget(m_shapeUp);
    scroll->addWidget(m_shapeDown);
    scroll->addWidget(more);
    galleryLayout->addLayout(scroll);
    scrollShapes(0);

    auto *galleryColumn = new QVBoxLayout;
    galleryColumn->setContentsMargins(0, 2, 2, 0);
    galleryColumn->addWidget(gallery);
    galleryColumn->addStretch(1);
    group->addLayout(galleryColumn);

    m_outline = smallButton(QStringLiteral("Outline"), group);
    m_outline->setIcon(icon(QStringLiteral("outline"), 16, dark()));
    m_outline->setDropDownMenu(mediaMenu(false));
    m_fill = smallButton(QStringLiteral("Fill"), group);
    m_fill->setIcon(icon(QStringLiteral("shapefill"), 16, dark()));
    m_fill->setDropDownMenu(mediaMenu(true));
    group->addLayout(column(m_outline, m_fill));
}

void HomeTab::scrollShapes(int delta)
{
    const int rows = (shapeCount + kShapeColumns - 1) / kShapeColumns;
    m_shapeRow = std::clamp(m_shapeRow + delta, 0, std::max(0, rows - kShapeRows));
    for (int i = 0; i < m_shapeButtons.size(); ++i) {
        const int row = i / kShapeColumns - m_shapeRow;
        m_shapeButtons[i]->move(1 + (i % kShapeColumns) * kShapeCell, 1 + row * kShapeCell);
        m_shapeButtons[i]->setVisible(row >= 0 && row < kShapeRows);
    }
    if (m_shapeUp)
        m_shapeUp->setEnabled(m_shapeRow > 0);
    if (m_shapeDown)
        m_shapeDown->setEnabled(m_shapeRow < rows - kShapeRows);
}

void HomeTab::buildSize()
{
    RibbonGroup *group = addGroup(QString());
    RibbonButton *size = bigButton(QStringLiteral("Size"), group);
    size->setIcon(icon(QStringLiteral("size"), 32, dark()));
    size->setDropDownMenu(sizeMenu());
    group->addWidget(size);
}

void HomeTab::buildColors()
{
    RibbonGroup *group = addGroup(QStringLiteral("Colors"));

    m_color1 = bigButton(QStringLiteral("Color\n1"), group);
    m_color1->setCheckable(true);
    m_color1->setToolTip(QStringLiteral("Color 1 (foreground color)"));
    connect(m_color1, &QToolButton::clicked, this, [this] {
        m_editor->state.activeColor = 1;
        m_editor->notifyUiState();
    });
    group->addWidget(m_color1);

    m_color2 = bigButton(QStringLiteral("Color\n2"), group);
    m_color2->setCheckable(true);
    m_color2->setToolTip(QStringLiteral("Color 2 (background color)"));
    connect(m_color2, &QToolButton::clicked, this, [this] {
        m_editor->state.activeColor = 2;
        m_editor->notifyUiState();
    });
    group->addWidget(m_color2);

    auto *grid = new QGridLayout;
    grid->setContentsMargins(2, 2, 2, 0);
    grid->setSpacing(1);
    for (int i = 0; i < 30; ++i) {
        RibbonButton *button = iconButton(QString(), group);
        button->setIconSize(QSize(17, 17));
        button->setFixedSize(21, 21);
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(button, &QToolButton::clicked, this, [this, i] {
            if (i >= 20 && i - 20 >= m_editor->state.customCount)
                return;
            m_editor->setColor(m_editor->state.activeColor, paletteColor(i));
        });
        connect(button, &QToolButton::customContextMenuRequested, this, [this, i](const QPoint &) {
            if (i >= 20 && i - 20 >= m_editor->state.customCount)
                return;
            m_editor->setColor(2, paletteColor(i));
        });
        grid->addWidget(button, i / 10, i % 10);
        m_paletteButtons.append(button);
    }
    auto *gridColumn = new QVBoxLayout;
    gridColumn->setContentsMargins(0, 0, 0, 0);
    gridColumn->addLayout(grid);
    gridColumn->addStretch(1);
    group->addLayout(gridColumn);

    RibbonButton *edit = bigButton(QStringLiteral("Edit\ncolors"), group);
    m_editColors = edit;
    edit->setDefaultAction(m_actions->get(ActionId::EditColors));
    edit->setIcon(spectrumIcon(dark()));
    group->addWidget(edit);
}

Rgb HomeTab::paletteColor(int index) const
{
    if (index < 20)
        return defaultPalette()[size_t(index)];
    const int custom = index - 20;
    return custom < m_editor->state.customCount ? m_editor->state.custom[custom]
                                                : Rgb(1, 1, 1);
}

QMenu *HomeTab::brushMenu()
{
    auto *menu = new QMenu(this);
    auto *widget = new QWidget(menu);
    auto *grid = new QGridLayout(widget);
    grid->setContentsMargins(3, 3, 3, 3);
    grid->setSpacing(2);
    for (int i = 0; i < brushCount; ++i) {
        const auto kind = BrushKind(i);
        RibbonButton *button = iconButton(QString::fromLatin1(brushName(kind)), widget);
        button->setIcon(QIcon(QPixmap::fromImage(brushPreview(kind, 44, 36))));
        button->setIconSize(QSize(44, 36));
        button->setFixedSize(50, 42);
        connect(button, &QToolButton::clicked, this, [this, kind, menu] {
            m_editor->state.brushKind = kind;
            m_editor->tools().select(ToolId::Brush);
            m_editor->notifyUiState();
            menu->close();
        });
        grid->addWidget(button, i / 3, i % 3);
    }
    auto *action = new QWidgetAction(menu);
    action->setDefaultWidget(widget);
    menu->addAction(action);
    return menu;
}

QMenu *HomeTab::shapeMenu()
{
    auto *menu = new QMenu(this);
    auto *widget = new QWidget(menu);
    auto *grid = new QGridLayout(widget);
    grid->setContentsMargins(2, 2, 2, 2);
    grid->setSpacing(0);
    for (int i = 0; i < shapeCount; ++i) {
        const auto kind = ShapeKind(i);
        RibbonButton *button = iconButton(QString::fromLatin1(shapeName(kind)), widget);
        button->setIcon(shapeIcon(kind, 16, dark()));
        button->setFixedSize(kShapeCell, kShapeCell);
        connect(button, &QToolButton::clicked, this, [this, kind, menu] {
            m_editor->state.shapeKind = kind;
            m_editor->tools().select(ToolId::Shape);
            m_editor->tools().settingsChanged();
            m_editor->notifyUiState();
            menu->close();
        });
        grid->addWidget(button, i / kShapeColumns, i % kShapeColumns);
    }
    auto *action = new QWidgetAction(menu);
    action->setDefaultWidget(widget);
    menu->addAction(action);
    return menu;
}

QMenu *HomeTab::mediaMenu(bool fill)
{
    auto *menu = new QMenu(this);
    for (int i = 0; i < mediaCount; ++i) {
        const auto kind = MediaKind(i);
        QString name = QString::fromLatin1(mediaName(kind));
        if (kind == MediaKind::None)
            name = fill ? QStringLiteral("No fill") : QStringLiteral("No outline");
        else if (kind == MediaKind::Solid)
            name = fill ? QStringLiteral("Solid color") : QStringLiteral("Solid color");
        QAction *action = menu->addAction(name);
        action->setCheckable(true);
        connect(action, &QAction::triggered, this, [this, kind, fill] {
            if (fill)
                m_editor->state.fill = kind;
            else
                m_editor->state.outline = kind;
            m_editor->tools().settingsChanged();
            m_editor->notifyUiState();
        });
    }
    connect(menu, &QMenu::aboutToShow, this, [this, menu, fill] {
        const MediaKind current = fill ? m_editor->state.fill : m_editor->state.outline;
        const QList<QAction *> actions = menu->actions();
        for (int i = 0; i < actions.size(); ++i)
            actions[i]->setChecked(i == int(current));
    });
    return menu;
}

QMenu *HomeTab::sizeMenu()
{
    auto *menu = new QMenu(this);
    connect(menu, &QMenu::aboutToShow, this, [this, menu] {
        menu->clear();
        ToolManager &tools = m_editor->tools();
        for (int i = 0; i < tools.sizeCount(); ++i) {
            const int value = tools.sizeValue(i);
            QPixmap bar(64, 16);
            bar.fill(Qt::transparent);
            {
                QPainter p(&bar);
                const int h = std::clamp(value, 1, 12);
                p.fillRect(QRect(2, (16 - h) / 2, 60, h), dark() ? QColor(0xE6, 0xE9, 0xEE) : Qt::black);
            }
            QAction *action = menu->addAction(QIcon(bar), QStringLiteral("%1px").arg(value));
            action->setCheckable(true);
            action->setChecked(value == tools.currentSize());
            connect(action, &QAction::triggered, this, [this, value] { m_editor->tools().setSize(value); });
        }
        menu->setEnabled(tools.hasSize());
    });
    return menu;
}

void HomeTab::sync()
{
    const ToolId tool = m_editor->state.tool;
    const bool isDark = dark();
    for (auto it = m_toolButtons.cbegin(); it != m_toolButtons.cend(); ++it)
        it.value()->setChecked(int(tool) == it.key());

    const bool selecting = tool == ToolId::SelectRect || tool == ToolId::SelectFree;
    m_select->setChecked(selecting);
    m_select->setIcon(icon(tool == ToolId::SelectFree ? QStringLiteral("select-free")
                                                      : QStringLiteral("select"),
                           32, isDark));
    m_brushes->setChecked(tool == ToolId::Brush);

    const bool shapeTool = tool == ToolId::Shape;
    for (int i = 0; i < m_shapeButtons.size(); ++i)
        m_shapeButtons[i]->setChecked(shapeTool && int(m_editor->state.shapeKind) == i);
    m_outline->setEnabled(shapeTool);
    const ShapeKind kind = m_editor->state.shapeKind;
    m_fill->setEnabled(shapeTool && kind != ShapeKind::Line && kind != ShapeKind::Curve);

    const bool hasSelection = m_editor->selection.active;
    for (ActionId id : { ActionId::Cut, ActionId::Copy, ActionId::Crop }) {
        if (QAction *action = m_actions->get(id))
            action->setEnabled(hasSelection);
    }
    if (m_transparent) {
        const QSignalBlocker block(m_transparent);
        m_transparent->setChecked(m_editor->state.transparentSelection);
    }

    m_color1->setChecked(m_editor->state.activeColor != 2);
    m_color2->setChecked(m_editor->state.activeColor == 2);
    m_color1->setIcon(QIcon(swatchPixmap(m_editor->state.color1.toQColor(), 28, isDark)));
    m_color2->setIcon(QIcon(swatchPixmap(m_editor->state.color2.toQColor(), 22, isDark)));
    for (int i = 0; i < m_paletteButtons.size(); ++i) {
        const bool empty = i >= 20 && i - 20 >= m_editor->state.customCount;
        m_paletteButtons[i]->setIcon(QIcon(swatchPixmap(
            empty ? QColor(Qt::transparent) : paletteColor(i).toQColor(), 17, isDark)));
        m_paletteButtons[i]->setToolTip(empty ? QString()
                                              : paletteColor(i).toQColor().name().toUpper());
    }
}

} // namespace lp
