#include "hometab.h"

#include "actions.h"
#include "core/brush/media.h"
#include "core/editor.h"
#include "core/palette.h"
#include "core/shapes/shapetable.h"
#include "core/tools/toolmanager.h"
#include "dialogs/editcolors.h"
#include "icons.h"

#include <QActionGroup>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>

namespace lp {

namespace {

QString colorStyle(const QColor &color)
{
    return QStringLiteral("background:%1; border:1px solid #404040; border-radius:2px;")
        .arg(color.name());
}

QToolButton *makeButton(const QString &iconName, const QString &text, bool big,
                        QWidget *parent)
{
    QToolButton *button = big ? bigButton(text, parent) : smallButton(text, parent);
    button->setIcon(icon(iconName, big ? 24 : 16));
    return button;
}

} // namespace

HomeTab::HomeTab(Editor *editor, Actions *actions, QWidget *parent)
    : RibbonTab(QStringLiteral("Home"), parent)
    , m_editor(editor)
    , m_actions(actions)
{
    // Clipboard
    RibbonGroup *clipboard = addGroup(QStringLiteral("Clipboard"));
    QToolButton *paste = makeButton(QStringLiteral("paste"), QStringLiteral("Paste"), true, clipboard);
    paste->setDefaultAction(m_actions->get(ActionId::Paste));
    clipboard->addWidget(paste);
    QVBoxLayout *clipColumn = new QVBoxLayout;
    QToolButton *cut = makeButton(QStringLiteral("cut"), QStringLiteral("Cut"), false, clipboard);
    cut->setDefaultAction(m_actions->get(ActionId::Cut));
    QToolButton *copy = makeButton(QStringLiteral("copy"), QStringLiteral("Copy"), false, clipboard);
    copy->setDefaultAction(m_actions->get(ActionId::Copy));
    clipColumn->addWidget(cut);
    clipColumn->addWidget(copy);
    clipboard->addLayout(clipColumn);

    // Image
    RibbonGroup *imageGroup = addGroup(QStringLiteral("Image"));
    QToolButton *selectMenuButton = makeButton(QStringLiteral("select"), QStringLiteral("Select"), false, imageGroup);
    auto *selectMenu = new QMenu(selectMenuButton);
    selectMenu->addAction(m_actions->get(ActionId::SelectRect));
    selectMenu->addAction(m_actions->get(ActionId::SelectFree));
    selectMenu->addAction(m_actions->get(ActionId::SelectAll));
    selectMenu->addAction(m_actions->get(ActionId::InvertSelection));
    selectMenu->addAction(m_actions->get(ActionId::DeleteSelection));
    QAction *transparent = selectMenu->addAction(QStringLiteral("Transparent selection"));
    transparent->setCheckable(true);
    transparent->setChecked(m_editor->state.transparentSelection);
    connect(transparent, &QAction::toggled, this, [this](bool on) {
        m_editor->state.transparentSelection = on;
        m_editor->notifyUiState();
    });
    selectMenuButton->setMenu(selectMenu);
    selectMenuButton->setPopupMode(QToolButton::InstantPopup);
    imageGroup->addWidget(selectMenuButton);

    QToolButton *crop = makeButton(QStringLiteral("crop"), QStringLiteral("Crop"), false, imageGroup);
    crop->setDefaultAction(m_actions->get(ActionId::Crop));
    imageGroup->addWidget(crop);
    QToolButton *resize = makeButton(QStringLiteral("resize"), QStringLiteral("Resize"), false, imageGroup);
    resize->setDefaultAction(m_actions->get(ActionId::Resize));
    imageGroup->addWidget(resize);

    QToolButton *rotateButton = makeButton(QStringLiteral("rotate"), QStringLiteral("Rotate"), false, imageGroup);
    auto *rotateMenu = new QMenu(rotateButton);
    rotateMenu->addAction(m_actions->get(ActionId::RotateRight));
    rotateMenu->addAction(m_actions->get(ActionId::RotateLeft));
    rotateMenu->addAction(m_actions->get(ActionId::Rotate180));
    rotateMenu->addSeparator();
    rotateMenu->addAction(m_actions->get(ActionId::FlipHorizontal));
    rotateMenu->addAction(m_actions->get(ActionId::FlipVertical));
    rotateMenu->addSeparator();
    rotateMenu->addAction(m_actions->get(ActionId::InvertColors));
    rotateButton->setMenu(rotateMenu);
    rotateButton->setPopupMode(QToolButton::InstantPopup);
    imageGroup->addWidget(rotateButton);

    // Tools 3x2
    RibbonGroup *tools = addGroup(QStringLiteral("Tools"));
    auto *toolGrid = new QGridLayout;
    toolGrid->setSpacing(1);
    int cell = 0;
    for (ToolId id : { ToolId::Pencil, ToolId::Fill, ToolId::Text,
                       ToolId::Eraser, ToolId::Picker, ToolId::Zoom }) {
        const char *names[] = { "Pencil", "Fill", "Text", "Eraser", "Picker", "Zoom" };
        const char *icons[] = { "pencil", "fill", "text", "eraser", "picker", "zoom" };
        const int i = cell;
        QToolButton *button = toolButton(id, QString::fromLatin1(icons[i]),
                                        QString::fromLatin1(names[i]), false, tools);
        toolGrid->addWidget(button, cell / 3, cell % 3);
        ++cell;
    }
    tools->addLayout(toolGrid);

    // Brushes and shapes
    RibbonGroup *brushes = addGroup(QStringLiteral("Brushes"));
    QToolButton *brushButton = makeButton(QStringLiteral("brushes"), QString(), true, brushes);
    brushButton->setMenu(brushMenu());
    brushButton->setPopupMode(QToolButton::InstantPopup);
    brushes->addWidget(brushButton);

    QToolButton *shapeButton = makeButton(QStringLiteral("shape"), QString(), true, brushes);
    shapeButton->setMenu(shapeMenu());
    shapeButton->setPopupMode(QToolButton::InstantPopup);
    brushes->addWidget(shapeButton);

    // Size / outline / fill
    RibbonGroup *stroke = addGroup(QStringLiteral("Size"));
    QToolButton *sizeButton = makeButton(QStringLiteral("size"), QString(), true, stroke);
    m_sizeMenu = sizeMenu();
    sizeButton->setMenu(m_sizeMenu);
    sizeButton->setPopupMode(QToolButton::InstantPopup);
    stroke->addWidget(sizeButton);

    QToolButton *outlineButton = makeButton(QStringLiteral("outline"), QStringLiteral("Outline"), false, stroke);
    outlineButton->setMenu(mediaMenu(false));
    outlineButton->setPopupMode(QToolButton::InstantPopup);
    stroke->addWidget(outlineButton);

    QToolButton *fillButton = makeButton(QStringLiteral("shapefill"), QStringLiteral("Fill"), false, stroke);
    fillButton->setMenu(mediaMenu(true));
    fillButton->setPopupMode(QToolButton::InstantPopup);
    stroke->addWidget(fillButton);

    // Colours
    RibbonGroup *colors = addGroup(QStringLiteral("Colours"));
    m_color1 = colorButton(1, colors);
    m_color2 = colorButton(2, colors);
    auto *colorRow = new QHBoxLayout;
    colorRow->setSpacing(2);
    colorRow->addWidget(m_color1);
    colorRow->addWidget(m_color2);
    colors->addLayout(colorRow);

    addPalette(colors);

    QToolButton *edit = makeButton(QStringLiteral("edit-colors"), QStringLiteral("Edit"), false, colors);
    connect(edit, &QToolButton::clicked, this, [this] { editColors(m_editor, this); });
    colors->addWidget(edit);

    connect(m_editor, &Editor::uiStateChanged, this, &HomeTab::sync);
    sync();
}

QToolButton *HomeTab::toolButton(ToolId id, const QString &iconName, const QString &text,
                                 bool big, RibbonGroup *group)
{
    QToolButton *button = makeButton(iconName, text, big, group);
    button->setCheckable(true);
    connect(button, &QToolButton::clicked, this, [this, id] { m_editor->tools().select(id); });
    group->addWidget(button);
    m_toolButtons.insert(int(id), button);
    return button;
}

QToolButton *HomeTab::colorButton(int which, RibbonGroup *group)
{
    auto *button = new QToolButton(group);
    button->setFixedSize(22, 22);
    button->setAutoRaise(true);
    button->setToolTip(which == 1 ? QStringLiteral("Colour 1") : QStringLiteral("Colour 2"));
    connect(button, &QToolButton::clicked, this, [this, which] {
        m_editor->state.activeColor = which;
        m_editor->notifyUiState();
    });
    return button;
}

void HomeTab::addPalette(RibbonGroup *group)
{
    auto *grid = new QGridLayout;
    grid->setSpacing(1);
    const auto defaults = defaultPalette();
    for (int i = 0; i < 30; ++i) {
        Rgb color;
        if (i < 20) {
            color = defaults[size_t(i)];
        } else {
            const int custom = i - 20;
            color = custom < m_editor->state.customCount ? m_editor->state.custom[custom]
                                                         : Rgb(1, 1, 1);
        }
        auto *button = new QToolButton(group);
        button->setFixedSize(18, 18);
        button->setAutoRaise(true);
        button->setStyleSheet(colorStyle(color.toQColor()));
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(button, &QToolButton::clicked, this, [this, color] {
            m_editor->setColor(m_editor->state.activeColor, color);
        });
        connect(button, &QToolButton::customContextMenuRequested, this, [this, color](const QPoint &) {
            m_editor->setColor(2, color);
        });
        grid->addWidget(button, i / 10, i % 10);
        m_paletteButtons.append(button);
    }
    group->addLayout(grid);
}

QMenu *HomeTab::brushMenu()
{
    auto *menu = new QMenu(this);
    for (int i = 0; i < brushCount; ++i) {
        const auto kind = BrushKind(i);
        QAction *action = menu->addAction(QString::fromLatin1(brushName(kind)));
        action->setIcon(QIcon(QPixmap::fromImage(brushPreview(kind, 32, 16))));
        connect(action, &QAction::triggered, this, [this, kind] {
            m_editor->state.brushKind = kind;
            m_editor->tools().select(ToolId::Brush);
            m_editor->notifyUiState();
        });
    }
    return menu;
}

QMenu *HomeTab::shapeMenu()
{
    auto *menu = new QMenu(this);
    for (int i = 0; i < shapeCount; ++i) {
        const auto kind = ShapeKind(i);
        QAction *action = menu->addAction(QString::fromLatin1(shapeName(kind)));
        connect(action, &QAction::triggered, this, [this, kind] {
            m_editor->state.shapeKind = kind;
            m_editor->tools().select(ToolId::Shape);
            m_editor->tools().settingsChanged();
            m_editor->notifyUiState();
        });
    }
    return menu;
}

QMenu *HomeTab::mediaMenu(bool fill)
{
    auto *menu = new QMenu(this);
    for (int i = 0; i < mediaCount; ++i) {
        const auto kind = MediaKind(i);
        QAction *action = menu->addAction(QString::fromLatin1(mediaName(kind)));
        connect(action, &QAction::triggered, this, [this, kind, fill] {
            if (fill)
                m_editor->state.fill = kind;
            else
                m_editor->state.outline = kind;
            m_editor->tools().settingsChanged();
            m_editor->notifyUiState();
        });
    }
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
            QAction *action = menu->addAction(QStringLiteral("%1 px").arg(value));
            action->setCheckable(true);
            action->setChecked(value == tools.currentSize());
            connect(action, &QAction::triggered, this, [this, value] { m_editor->tools().setSize(value); });
        }
    });
    return menu;
}

void HomeTab::sync()
{
    for (auto it = m_toolButtons.cbegin(); it != m_toolButtons.cend(); ++it)
        it.value()->setChecked(int(m_editor->state.tool) == it.key());
    if (m_color1)
        m_color1->setStyleSheet(colorStyle(m_editor->state.color1.toQColor()));
    if (m_color2)
        m_color2->setStyleSheet(colorStyle(m_editor->state.color2.toQColor()));
}

} // namespace lp
