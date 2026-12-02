#include "mainwindow.h"

#include "actions.h"
#include "canvasview.h"
#include "clipboard.h"
#include "core/appinfo.h"
#include "core/editor.h"
#include "core/io/imageio.h"
#include "core/recent.h"
#include "core/selection.h"
#include "core/settings.h"
#include "core/tools/toolmanager.h"
#include "dialogs/about.h"
#include "dialogs/editcolors.h"
#include "dialogs/properties.h"
#include "dialogs/resizeskew.h"
#include "fullscreen.h"
#include "icons.h"
#include "platform/platform.h"
#include "print.h"
#include "ribbon/hometab.h"
#include "ribbon/ribbon.h"
#include "ribbon/texttab.h"
#include "theme.h"
#include "thumbnail.h"
#include "titlebar.h"

#include <QAction>
#include <QCheckBox>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QCursor>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QWindow>
#include <QPainter>
#include <QScreen>
#include <QSlider>
#include <QStandardPaths>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>

#include <cmath>

namespace lp {

namespace {

// "100%", "12.5%": no trailing ".0" like the original status bar.
QString formatZoom(double zoom)
{
    return QLocale().toString(zoom * 100.0, 'g', 4) + QLatin1Char('%');
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_editor(std::make_unique<Editor>())
    , m_actions(std::make_unique<Actions>())
{
    setWindowTitle(QStringLiteral("Untitled - Paint"));
    resize(1000, 700);
    setAcceptDrops(true);
    qApp->installEventFilter(this);

    loadSettings(*m_editor);
    // Apply the saved theme before building widgets, so pixmap icons and
    // glyphs are created for the right light/dark palette.
    refreshTheme();

    // Client-side decorations: Paint's own title bar and a thin border. The
    // window manager still moves, resizes and snaps the window.
    m_customFrame = m_editor->state.customTitleBar
        && qEnvironmentVariableIsEmpty("SEVENPAINT_NATIVE_DECORATIONS");
    if (m_customFrame) {
        setWindowFlag(Qt::FramelessWindowHint, true);
        updateFrameMargins();
    }

    m_clipboard = std::make_unique<QtClipboardPort>(QGuiApplication::clipboard());
    m_editor->setClipboard(m_clipboard.get());

    buildActions();

    m_canvas = new CanvasView(m_editor.get(), this);
    setCentralWidget(m_canvas);

    m_ribbon = new Ribbon(this);
    setMenuWidget(m_ribbon);
    buildRibbon();
    buildStatusBar();
    connectEditor();

    newDocument();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildActions()
{
    using A = ActionId;
    auto add = [this](A id, const QString &text, const QKeySequence &key = QKeySequence()) {
        return m_actions->create(id, text, key);
    };

    add(A::New, QStringLiteral("New"), QKeySequence::New);
    add(A::Open, QStringLiteral("Open"), QKeySequence::Open);
    add(A::Save, QStringLiteral("Save"), QKeySequence::Save);
    add(A::SaveAs, QStringLiteral("Save as"), QKeySequence(Qt::Key_F12));
    add(A::SaveAsPng, QStringLiteral("PNG"));
    add(A::SaveAsJpeg, QStringLiteral("JPEG"));
    add(A::SaveAsBmp24, QStringLiteral("24-bit Bitmap"));
    add(A::SaveAsBmp8, QStringLiteral("256 Colour Bitmap"));
    add(A::SaveAsBmp4, QStringLiteral("16 Colour Bitmap"));
    add(A::SaveAsBmp1, QStringLiteral("Monochrome Bitmap"));
    add(A::SaveAsGif, QStringLiteral("GIF"));
    add(A::SaveAsTiff, QStringLiteral("TIFF"));
    add(A::Print, QStringLiteral("Print"), QKeySequence::Print);
    add(A::PageSetup, QStringLiteral("Page setup"));
    add(A::PrintPreview, QStringLiteral("Print preview"));
    add(A::Scanner, QStringLiteral("From scanner or camera"));
    add(A::Email, QStringLiteral("Send in e-mail"));
    add(A::WallpaperFill, QStringLiteral("Fill"));
    add(A::WallpaperTile, QStringLiteral("Tile"));
    add(A::WallpaperCenter, QStringLiteral("Centre"));
    add(A::Properties, QStringLiteral("Properties"), QKeySequence(QStringLiteral("Ctrl+E")));
    add(A::About, QStringLiteral("About Paint"), QKeySequence(Qt::Key_F1));
    add(A::Exit, QStringLiteral("Exit"), QKeySequence(QStringLiteral("Alt+F4")));

    add(A::Undo, QStringLiteral("Undo"), QKeySequence::Undo);
    add(A::Redo, QStringLiteral("Redo"), QKeySequence::Redo);
    add(A::Cut, QStringLiteral("Cut"), QKeySequence::Cut);
    add(A::Copy, QStringLiteral("Copy"), QKeySequence::Copy);
    add(A::Paste, QStringLiteral("Paste"), QKeySequence::Paste);
    add(A::PasteFrom, QStringLiteral("Paste from"));
    add(A::SelectAll, QStringLiteral("Select all"), QKeySequence::SelectAll);
    add(A::InvertSelection, QStringLiteral("Invert selection"));
    add(A::DeleteSelection, QStringLiteral("Delete"), QKeySequence(Qt::Key_Delete));
    add(A::TransparentSelection, QStringLiteral("Transparent selection"));
    add(A::SelectRect, QStringLiteral("Rectangular selection"));
    add(A::SelectFree, QStringLiteral("Free-form selection"));
    add(A::Crop, QStringLiteral("Crop"), QKeySequence(QStringLiteral("Ctrl+Shift+X")));
    add(A::Resize, QStringLiteral("Resize"), QKeySequence(QStringLiteral("Ctrl+W")));
    add(A::RotateRight, QStringLiteral("Rotate right"));
    add(A::RotateLeft, QStringLiteral("Rotate left"));
    add(A::Rotate180, QStringLiteral("Rotate 180"));
    add(A::FlipHorizontal, QStringLiteral("Flip horizontal"));
    add(A::FlipVertical, QStringLiteral("Flip vertical"));
    add(A::InvertColors, QStringLiteral("Invert colours"), QKeySequence(QStringLiteral("Ctrl+Shift+I")));
    add(A::EditColors, QStringLiteral("Edit colours"));

    add(A::ShowRulers, QStringLiteral("Rulers"), QKeySequence(QStringLiteral("Ctrl+R")));
    add(A::ShowGrid, QStringLiteral("Gridlines"), QKeySequence(QStringLiteral("Ctrl+G")));
    add(A::ShowStatusBar, QStringLiteral("Status bar"));
    add(A::ZoomIn, QStringLiteral("Zoom in"), QKeySequence(QStringLiteral("Ctrl+PageUp")));
    add(A::ZoomOut, QStringLiteral("Zoom out"), QKeySequence(QStringLiteral("Ctrl+PageDown")));
    add(A::Zoom100, QStringLiteral("100%"));
    add(A::FullScreen, QStringLiteral("Full screen"), QKeySequence(Qt::Key_F11));
    add(A::Thumbnail, QStringLiteral("Thumbnail"));
    add(A::ThemeAuto, QStringLiteral("Auto"));
    add(A::ThemeLight, QStringLiteral("Light"));
    add(A::ThemeDark, QStringLiteral("Dark"));
    add(A::SizeSmaller, QStringLiteral("Smaller"), QKeySequence(QStringLiteral("Ctrl+-")));
    add(A::SizeLarger, QStringLiteral("Larger"), QKeySequence(QStringLiteral("Ctrl++")));

    const QList<QPair<ActionId, const char *>> actionIcons {
        { A::New, "new" }, { A::Open, "open" }, { A::Save, "save" }, { A::SaveAs, "saveas" },
        { A::Print, "print" }, { A::Scanner, "scanner" }, { A::Email, "email" },
        { A::Properties, "properties" }, { A::About, "about" }, { A::Exit, "exit" },
        { A::Undo, "undo" }, { A::Redo, "redo" }, { A::Cut, "cut" }, { A::Copy, "copy" },
        { A::Paste, "paste" }, { A::PasteFrom, "paste" },
        { A::SelectRect, "select-rect" }, { A::SelectFree, "select-free" },
        { A::SelectAll, "select-all" }, { A::InvertSelection, "invert-sel" },
        { A::DeleteSelection, "delete" }, { A::TransparentSelection, "transparent" },
        { A::Crop, "crop" }, { A::Resize, "resize" },
        { A::RotateRight, "rotate-r" }, { A::RotateLeft, "rotate-l" },
        { A::Rotate180, "rotate-180" }, { A::FlipHorizontal, "flip-h" },
        { A::FlipVertical, "flip-v" },
        { A::ShowRulers, "rulers" }, { A::ShowGrid, "grid" },
        { A::ShowStatusBar, "statusbar" }, { A::FullScreen, "fullscreen" },
        { A::Thumbnail, "thumbnail" }, { A::EditColors, "edit-colors" },
        { A::SizeSmaller, "size" }, { A::SizeLarger, "size" },
    };
    for (const auto &entry : actionIcons) {
        if (QAction *action = m_actions->get(entry.first))
            action->setIcon(icon(QString::fromLatin1(entry.second), 16));
    }

    connect(m_actions->get(A::New), &QAction::triggered, this, &MainWindow::newDocument);    connect(m_actions->get(A::Open), &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Open"), QString(),
            QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif *.tif *.tiff *.ico *.svg);;All files (*)"));
        if (!path.isEmpty())
            openFile(path);
    });
    connect(m_actions->get(A::Save), &QAction::triggered, this, &MainWindow::saveFile);
    connect(m_actions->get(A::SaveAs), &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(m_actions->get(A::Print), &QAction::triggered, this, [this] { printImage(m_editor.get(), this, false); });
    connect(m_actions->get(A::PrintPreview), &QAction::triggered, this, [this] { printImage(m_editor.get(), this, true); });
    connect(m_actions->get(A::PageSetup), &QAction::triggered, this, [this] { pageSetup(m_editor.get(), this); });
    connect(m_actions->get(A::Exit), &QAction::triggered, this, &MainWindow::close);
    connect(m_actions->get(A::Undo), &QAction::triggered, m_editor.get(), &Editor::undo);
    connect(m_actions->get(A::Redo), &QAction::triggered, m_editor.get(), &Editor::redo);
    connect(m_actions->get(A::Cut), &QAction::triggered, this, &MainWindow::cutSelection);
    connect(m_actions->get(A::Copy), &QAction::triggered, this, &MainWindow::copySelection);
    connect(m_actions->get(A::Paste), &QAction::triggered, this, &MainWindow::pasteClipboard);
    connect(m_actions->get(A::PasteFrom), &QAction::triggered, this, &MainWindow::pasteFromFile);
    connect(m_actions->get(A::SelectAll), &QAction::triggered, this, [this] { selSelectAll(*m_editor); });
    connect(m_actions->get(A::SelectRect), &QAction::triggered, this, [this] { m_editor->tools().select(ToolId::SelectRect); });
    connect(m_actions->get(A::SelectFree), &QAction::triggered, this, [this] { m_editor->tools().select(ToolId::SelectFree); });
    connect(m_actions->get(A::InvertSelection), &QAction::triggered, this, [this] { selInvert(*m_editor); });
    connect(m_actions->get(A::DeleteSelection), &QAction::triggered, this, [this] { selDelete(*m_editor); });
    connect(m_actions->get(A::InvertColors), &QAction::triggered, m_editor.get(), &Editor::invert);
    connect(m_actions->get(A::Crop), &QAction::triggered, m_editor.get(), &Editor::crop);
    connect(m_actions->get(A::RotateRight), &QAction::triggered, this, [this] { m_editor->rotate(1); });
    connect(m_actions->get(A::RotateLeft), &QAction::triggered, this, [this] { m_editor->rotate(3); });
    connect(m_actions->get(A::Rotate180), &QAction::triggered, this, [this] { m_editor->rotate(2); });
    connect(m_actions->get(A::FlipHorizontal), &QAction::triggered, this, [this] { m_editor->flip(true); });
    connect(m_actions->get(A::FlipVertical), &QAction::triggered, this, [this] { m_editor->flip(false); });

    connect(m_actions->get(A::ShowRulers), &QAction::toggled, m_editor.get(), [this](bool on) {
        m_editor->state.showRulers = on;
        m_editor->notifyUiState();
    });
    connect(m_actions->get(A::ShowGrid), &QAction::toggled, m_editor.get(), [this](bool on) {
        m_editor->state.showGrid = on;
        m_canvas->viewport()->update();
    });
    connect(m_actions->get(A::ShowStatusBar), &QAction::toggled, this, [this](bool on) {
        statusBar()->setVisible(on);
    });
    connect(m_actions->get(A::ZoomIn), &QAction::triggered, this, [this] { m_canvas->zoomStep(1); });
    connect(m_actions->get(A::ZoomOut), &QAction::triggered, this, [this] { m_canvas->zoomStep(-1); });
    connect(m_actions->get(A::Zoom100), &QAction::triggered, this, [this] { m_canvas->setZoom(1.0); });
    connect(m_actions->get(A::FullScreen), &QAction::triggered, this, &MainWindow::toggleFullScreen);
    connect(m_actions->get(A::Thumbnail), &QAction::triggered, this, &MainWindow::toggleThumbnail);
    connect(m_actions->get(A::SizeSmaller), &QAction::triggered, this, [this] { m_editor->tools().sizeStep(-1); });
    connect(m_actions->get(A::SizeLarger), &QAction::triggered, this, [this] { m_editor->tools().sizeStep(1); });
    connect(m_actions->get(A::ThemeAuto), &QAction::triggered, this, [this] { setTheme(0); });
    connect(m_actions->get(A::ThemeLight), &QAction::triggered, this, [this] { setTheme(1); });
    connect(m_actions->get(A::ThemeDark), &QAction::triggered, this, [this] { setTheme(2); });
    connect(m_actions->get(A::Email), &QAction::triggered, this, &MainWindow::sendEmail);
    connect(m_actions->get(A::Scanner), &QAction::triggered, this, &MainWindow::scanImage);
    connect(m_actions->get(A::WallpaperFill), &QAction::triggered, this, [this] { setWallpaper(0); });
    connect(m_actions->get(A::WallpaperTile), &QAction::triggered, this, [this] { setWallpaper(1); });
    connect(m_actions->get(A::WallpaperCenter), &QAction::triggered, this, [this] { setWallpaper(2); });
    connect(m_actions->get(A::About), &QAction::triggered, this, [this] { showAbout(this); });
    connect(m_actions->get(A::Properties), &QAction::triggered, this, [this] {
        PropertiesDialog dialog(m_editor.get(), this);
        dialog.exec();
    });
    connect(m_actions->get(A::Resize), &QAction::triggered, this, [this] {
        ResizeSkewDialog dialog(m_editor.get(), this);
        dialog.exec();
    });
    connect(m_actions->get(A::EditColors), &QAction::triggered, this, [this] {
        editColors(m_editor.get(), this);
    });

    for (A a : { A::ShowRulers, A::ShowGrid, A::ShowStatusBar, A::TransparentSelection,
                 A::ThemeAuto, A::ThemeLight, A::ThemeDark }) {
        m_actions->get(a)->setCheckable(true);
    }
    auto *themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);
    for (A id : { A::ThemeAuto, A::ThemeLight, A::ThemeDark }) {
        themeGroup->addAction(m_actions->get(id));
    }
    PlatformServices &platform = PlatformServices::instance();
    m_actions->get(A::Scanner)->setEnabled(platform.canScan());
    m_actions->get(A::Email)->setEnabled(platform.canSendEmail());
    for (A id : { A::WallpaperFill, A::WallpaperTile, A::WallpaperCenter })
        m_actions->get(id)->setEnabled(platform.canSetWallpaper());
    if (!platform.canScan())
        m_actions->get(A::Scanner)->setToolTip(QStringLiteral("No scanner is available"));
    if (!platform.canSendEmail())
        m_actions->get(A::Email)->setToolTip(QStringLiteral("No e-mail client is available"));
    if (!platform.canSetWallpaper())
        for (A id : { A::WallpaperFill, A::WallpaperTile, A::WallpaperCenter })
            m_actions->get(id)->setToolTip(QStringLiteral("Setting the wallpaper is unavailable"));
    m_actions->get(A::ShowRulers)->setChecked(m_editor->state.showRulers);
    m_actions->get(A::ShowGrid)->setChecked(m_editor->state.showGrid);
    m_actions->get(A::ShowStatusBar)->setChecked(m_editor->state.showStatus);
    m_actions->get(A::ThemeAuto)->setChecked(m_editor->state.themeMode == ThemeMode::Auto);
    m_actions->get(A::ThemeLight)->setChecked(m_editor->state.themeMode == ThemeMode::Light);
    m_actions->get(A::ThemeDark)->setChecked(m_editor->state.themeMode == ThemeMode::Dark);

    for (A a : { A::ShowRulers, A::ShowGrid, A::ShowStatusBar }) {
        addAction(m_actions->get(a));
    }
}

void MainWindow::buildFileMenu()
{
    QMenu *file = new QMenu(QStringLiteral("File"), this);
    m_fileMenu = file;
    file->addAction(m_actions->get(ActionId::New));
    file->addAction(m_actions->get(ActionId::Open));
    file->addAction(m_actions->get(ActionId::Save));
    QMenu *saveAs = file->addMenu(QStringLiteral("Save as"));
    const QList<QPair<ActionId, QString>> saveFormats {
        { ActionId::SaveAsPng, QStringLiteral("png") },
        { ActionId::SaveAsJpeg, QStringLiteral("jpeg") },
        { ActionId::SaveAsBmp24, QStringLiteral("bmp24") },
        { ActionId::SaveAsBmp8, QStringLiteral("bmp8") },
        { ActionId::SaveAsBmp4, QStringLiteral("bmp4") },
        { ActionId::SaveAsBmp1, QStringLiteral("bmp1") },
        { ActionId::SaveAsGif, QStringLiteral("gif") },
        { ActionId::SaveAsTiff, QStringLiteral("tiff") },
    };
    for (const auto &entry : saveFormats) {
        saveAs->addAction(m_actions->get(entry.first));
        const QString format = entry.second;
        connect(m_actions->get(entry.first), &QAction::triggered, this, [this, format] {
            saveFileAsFormat(format);
        });
    }
    QMenu *print = file->addMenu(QStringLiteral("Print"));
    print->addAction(m_actions->get(ActionId::Print));
    print->addAction(m_actions->get(ActionId::PageSetup));
    print->addAction(m_actions->get(ActionId::PrintPreview));
    file->addAction(m_actions->get(ActionId::Scanner));
    file->addAction(m_actions->get(ActionId::Email));
    QMenu *wallpaper = file->addMenu(QStringLiteral("Set as desktop background"));
    wallpaper->addAction(m_actions->get(ActionId::WallpaperFill));
    wallpaper->addAction(m_actions->get(ActionId::WallpaperTile));
    wallpaper->addAction(m_actions->get(ActionId::WallpaperCenter));
    file->addSeparator();
    file->addAction(m_actions->get(ActionId::Properties));
    file->addAction(m_actions->get(ActionId::About));

    QMenu *recent = file->addMenu(QStringLiteral("Recent pictures"));
    auto populateRecent = [this, recent] {
        recent->clear();
        const QStringList entries = RecentFiles().entries();
        for (const QString &path : entries) {
            QAction *action = recent->addAction(path);
            connect(action, &QAction::triggered, this, [this, path] { openFile(path); });
        }
        recent->setEnabled(!entries.isEmpty());
    };
    connect(recent, &QMenu::aboutToShow, this, populateRecent);
    populateRecent();

    file->addSeparator();
    file->addAction(m_actions->get(ActionId::Exit));
}

void MainWindow::buildQuickAccess()
{
    auto *qat = new QWidget(this);
    auto *layout = new QHBoxLayout(qat);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    for (ActionId id : { ActionId::Save, ActionId::Undo, ActionId::Redo }) {
        RibbonButton *button = iconButton(m_actions->get(id)->text(), qat);
        button->setDefaultAction(m_actions->get(id));
        button->setFixedSize(22, 22);
        layout->addWidget(button);
    }
    // "Customize Quick Access Toolbar" arrow of the original.
    RibbonButton *customize = iconButton(QStringLiteral("Customize Quick Access Toolbar"), qat);
    customize->setFixedSize(14, 22);
    auto *customizeMenu = new QMenu(customize);
    for (ActionId id : { ActionId::Save, ActionId::Undo, ActionId::Redo })
        customizeMenu->addAction(m_actions->get(id));
    customize->setDropDownMenu(customizeMenu);
    layout->addWidget(customize);
    m_ribbon->setQuickAccess(new TitleBar(this, qat, m_customFrame));
}

void MainWindow::buildRibbon()
{
    buildFileMenu();
    m_ribbon->setFileMenu(m_fileMenu);
    m_ribbon->addTabWidget(new HomeTab(m_editor.get(), m_actions.get(), m_ribbon));

    RibbonTab *view = m_ribbon->addTab(QStringLiteral("View"));
    const bool darkIcons = palette().color(QPalette::Window).lightness() < 128;
    auto large = [&](RibbonGroup *group, const QString &label, ActionId id, const char *iconName) {
        RibbonButton *button = bigButton(label, group);
        button->setDefaultAction(m_actions->get(id));
        button->setIcon(icon(QString::fromLatin1(iconName), 32, darkIcons));
        group->addWidget(button);
        return button;
    };
    RibbonGroup *zoom = view->addGroup(QStringLiteral("Zoom"));
    large(zoom, QStringLiteral("Zoom\nin"), ActionId::ZoomIn, "zoom-in");
    large(zoom, QStringLiteral("Zoom\nout"), ActionId::ZoomOut, "zoom-out");
    large(zoom, QStringLiteral("100\n%"), ActionId::Zoom100, "zoom-100");

    RibbonGroup *showHide = view->addGroup(QStringLiteral("Show or hide"));
    auto *checks = new QVBoxLayout;
    checks->setContentsMargins(4, 3, 4, 0);
    checks->setSpacing(2);
    for (ActionId id : { ActionId::ShowRulers, ActionId::ShowGrid, ActionId::ShowStatusBar }) {
        QAction *action = m_actions->get(id);
        auto *box = new QCheckBox(action->text(), showHide);
        box->setFocusPolicy(Qt::NoFocus);
        box->setChecked(action->isChecked());
        connect(box, &QCheckBox::toggled, action, &QAction::setChecked);
        connect(action, &QAction::toggled, box, &QCheckBox::setChecked);
        checks->addWidget(box);
    }
    checks->addStretch(1);
    showHide->addLayout(checks);

    RibbonGroup *display = view->addGroup(QStringLiteral("Display"));
    large(display, QStringLiteral("Full\nscreen"), ActionId::FullScreen, "fullscreen");
    large(display, QStringLiteral("Thumbnail"), ActionId::Thumbnail, "thumbnail");

    // Linux addition: light/dark theme selection.
    RibbonGroup *themeGroup = view->addGroup(QStringLiteral("Theme"));
    auto *themes = new QVBoxLayout;
    themes->setContentsMargins(0, 1, 0, 0);
    themes->setSpacing(0);
    for (ActionId id : { ActionId::ThemeAuto, ActionId::ThemeLight, ActionId::ThemeDark }) {
        RibbonButton *button = smallButton(m_actions->get(id)->text(), themeGroup);
        button->setDefaultAction(m_actions->get(id));
        button->setIcon(icon(QStringLiteral("opaque"), 16, darkIcons));
        themes->addWidget(button);
    }
    themes->addStretch(1);
    themeGroup->addLayout(themes);

    auto *textTab = new TextTab(m_editor.get(), m_ribbon);
    m_ribbon->addTabWidget(textTab);
    m_ribbon->setTabVisible(textTab, false);
    connect(m_editor.get(), &Editor::textEditingChanged, this, [this, textTab](bool active) {
        m_ribbon->setTabVisible(textTab, active);
        if (active)
            m_ribbon->setCurrentTabWidget(textTab);
    });

    connect(m_editor.get(), &Editor::textEditingChanged, this, [this](bool active) {
        // While the text tool is editing, these keys belong to the tool.
        // Cut and Copy follow the selection state in the Home tab.
        for (ActionId id : { ActionId::SelectAll, ActionId::Paste, ActionId::DeleteSelection }) {
            if (QAction *action = m_actions->get(id))
                action->setEnabled(!active);
        }
    });

    m_ribbon->setHelpAction(m_actions->get(ActionId::About));
    m_ribbon->setCurrentTab(0);
    buildQuickAccess();
}

namespace {

// Small status-bar glyphs drawn like the original: move cross, circled
// zoom buttons.
QIcon statusGlyph(const QString &name, bool dark)
{
    const qreal dpr = 2.0;
    QPixmap pm(QSize(16, 16) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor ink = dark ? QColor(0xC8, 0xCE, 0xD6) : QColor(0x3A, 0x44, 0x52);
    p.setPen(QPen(ink, 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (name == QLatin1String("move")) {
        p.drawLine(QPointF(8, 2), QPointF(8, 14));
        p.drawLine(QPointF(2, 8), QPointF(14, 8));
        for (const QPolygonF &head : { QPolygonF({ QPointF(6, 4), QPointF(8, 2), QPointF(10, 4) }),
                                       QPolygonF({ QPointF(6, 12), QPointF(8, 14), QPointF(10, 12) }),
                                       QPolygonF({ QPointF(4, 6), QPointF(2, 8), QPointF(4, 10) }),
                                       QPolygonF({ QPointF(12, 6), QPointF(14, 8), QPointF(12, 10) }) })
            p.drawPolyline(head);
    } else {
        p.setBrush(dark ? QColor(0x30, 0x34, 0x3B) : Qt::white);
        p.drawEllipse(QRectF(2, 2, 12, 12));
        p.drawLine(QPointF(5, 8), QPointF(11, 8));
        if (name == QLatin1String("plus"))
            p.drawLine(QPointF(8, 5), QPointF(8, 11));
    }
    return QIcon(pm);
}

} // namespace

void MainWindow::buildStatusBar()
{
    const bool dark = palette().color(QPalette::Window).lightness() < 128;
    statusBar()->setSizeGripEnabled(true);
    auto makeCell = [this](QLabel **label, const QIcon &glyph, int width) -> QWidget * {
        auto *cell = new QWidget(this);
        cell->setFixedWidth(width);
        auto *layout = new QHBoxLayout(cell);
        layout->setContentsMargins(6, 0, 4, 0);
        layout->setSpacing(5);
        auto *iconLabel = new QLabel(cell);
        iconLabel->setPixmap(glyph.pixmap(16, 16));
        layout->addWidget(iconLabel);
        *label = new QLabel(cell);
        layout->addWidget(*label, 1);
        return cell;
    };
    auto separator = [this] {
        auto *line = new QFrame(this);
        line->setFrameShape(QFrame::VLine);
        line->setFrameShadow(QFrame::Plain);
        line->setStyleSheet(QStringLiteral("color: rgba(128, 128, 128, 110);"));
        line->setFixedHeight(16);
        return line;
    };

    // Left-aligned fixed cells: position, selection size, image size, file size.
    statusBar()->addWidget(makeCell(&m_statusPos, statusGlyph(QStringLiteral("move"), dark), 150));
    statusBar()->addWidget(separator());
    statusBar()->addWidget(makeCell(&m_statusSel, icon(QStringLiteral("select"), 16, dark), 150));
    statusBar()->addWidget(separator());
    statusBar()->addWidget(makeCell(&m_statusSize, icon(QStringLiteral("resize"), 16, dark), 160));
    statusBar()->addWidget(separator());
    statusBar()->addWidget(makeCell(&m_statusFile, icon(QStringLiteral("save"), 16, dark), 160));
    statusBar()->addWidget(separator());
    m_statusPos->clear();

    m_statusZoom = new QLabel(QStringLiteral("100%"), this);
    m_statusZoom->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_statusZoom->setMinimumWidth(44);
    auto *minus = new QToolButton(this);
    minus->setIcon(statusGlyph(QStringLiteral("minus"), dark));
    minus->setAutoRaise(true);
    minus->setToolTip(QStringLiteral("Zoom out"));
    m_zoomSlider = new QSlider(Qt::Horizontal, this);
    m_zoomSlider->setRange(-30, 30);
    m_zoomSlider->setPageStep(5);
    m_zoomSlider->setFixedWidth(100);
    auto *plus = new QToolButton(this);
    plus->setIcon(statusGlyph(QStringLiteral("plus"), dark));
    plus->setAutoRaise(true);
    plus->setToolTip(QStringLiteral("Zoom in"));
    auto *zoomCell = new QWidget(this);
    auto *zoomLayout = new QHBoxLayout(zoomCell);
    zoomLayout->setContentsMargins(4, 0, 8, 0);
    zoomLayout->setSpacing(2);
    zoomLayout->addWidget(m_statusZoom);
    zoomLayout->addSpacing(6);
    zoomLayout->addWidget(minus);
    zoomLayout->addWidget(m_zoomSlider);
    zoomLayout->addWidget(plus);
    statusBar()->addPermanentWidget(zoomCell);

    connect(minus, &QToolButton::clicked, this, [this] { m_canvas->zoomStep(-1); });
    connect(plus, &QToolButton::clicked, this, [this] { m_canvas->zoomStep(1); });
    connect(m_zoomSlider, &QSlider::valueChanged, this, [this](int value) {
        if (m_updatingZoom)
            return;
        m_canvas->setZoom(std::pow(2.0, value / 10.0));
    });
}

void MainWindow::connectEditor()
{
    Editor *e = m_editor.get();
    connect(e, &Editor::titleChanged, this, &MainWindow::updateTitle);
    connect(e, &Editor::statusChanged, this, &MainWindow::updateStatus);
    connect(e, &Editor::uiStateChanged, this, &MainWindow::updateStatus);
    connect(e, &Editor::errorRaised, this, [this](const QString &message) {
        QMessageBox::warning(this, QStringLiteral("Paint"), message);
    });
    connect(e, &Editor::contextMenuRequested, this, &MainWindow::showCanvasContextMenu);
    connect(m_canvas, &CanvasView::zoomChanged, this, [this](double zoom) {
        m_statusZoom->setText(formatZoom(zoom));
        updateZoomSlider(zoom);
    });
    connect(m_canvas, &CanvasView::mouseMoved, this, [this](QPoint pos) {
        m_statusPos->setText(pos.x() < 0 ? QString()
                                         : QStringLiteral("%1, %2px").arg(pos.x()).arg(pos.y()));
    });
}

void MainWindow::newDocument()
{
    if (!confirmDiscard())
        return;
    m_editor->toolCancel();
    const QScreen *screen = QGuiApplication::primaryScreen();
    QSize available = screen ? screen->availableGeometry().size() : QSize(1024, 768);
    int width = qMax(320, int(available.width() * 0.8) - 60);
    int height = qMax(240, int(available.height() * 0.8) - 230);
    // CPBApp::InitInstance ignores stored sizes above 5000.
    if (m_editor->state.bmpWidth > 0 && m_editor->state.bmpHeight > 0
        && m_editor->state.bmpWidth <= 5000 && m_editor->state.bmpHeight <= 5000) {
        width = m_editor->state.bmpWidth;
        height = m_editor->state.bmpHeight;
    }

    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    m_editor->selection = Selection();
    m_editor->undoClear();
    m_editor->setImage(image);
    m_editor->tools().select(ToolId::Pencil);
    m_canvas->updateView();
    updateTitle();
}

bool MainWindow::openFile(const QString &path)
{
    if (!confirmDiscard())
        return false;
    m_editor->toolCancel();
    QImage image;
    double dpiX = 96, dpiY = 96;
    QString error;
    if (!loadImage(path, &image, &dpiX, &dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Open"), error);
        return false;
    }
    m_editor->undoClear();
    m_editor->selection = Selection();
    m_editor->setImage(image, path);
    m_editor->document.dpiX = dpiX;
    m_editor->document.dpiY = dpiY;
    m_canvas->updateView();
    RecentFiles().add(path);
    updateTitle();
    return true;
}

bool MainWindow::saveFile()
{
    m_editor->toolCommitPending();
    if (m_editor->document.filename.isEmpty())
        return saveFileAs();
    QString error;
    if (!saveImage(m_editor->document.image, m_editor->document.filename,
                   formatFromPath(m_editor->document.filename),
                   m_editor->document.dpiX, m_editor->document.dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save"), error);
        return false;
    }
    m_editor->document.dirty = false;
    RecentFiles().add(m_editor->document.filename);
    updateTitle();
    return true;
}

bool MainWindow::saveFileAs()
{
    m_editor->toolCommitPending();
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString selectedFilter;
    QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save as"), pictures,
        QStringLiteral("PNG (*.png);;JPEG (*.jpg *.jpeg);;24-bit Bitmap (*.bmp);;"
                       "256 Colour Bitmap (*.bmp);;16 Colour Bitmap (*.bmp);;"
                       "Monochrome Bitmap (*.bmp);;GIF (*.gif);;TIFF (*.tif *.tiff)"),
        &selectedFilter);
    if (path.isEmpty())
        return false;

    QString format;
    if (QFileInfo(path).suffix().isEmpty()) {
        if (selectedFilter.startsWith(QStringLiteral("PNG")))
            format = QStringLiteral("png");
        else if (selectedFilter.startsWith(QStringLiteral("JPEG")))
            format = QStringLiteral("jpeg");
        else if (selectedFilter.startsWith(QStringLiteral("256")))
            format = QStringLiteral("bmp8");
        else if (selectedFilter.startsWith(QStringLiteral("16")))
            format = QStringLiteral("bmp4");
        else if (selectedFilter.startsWith(QStringLiteral("Monochrome")))
            format = QStringLiteral("bmp1");
        else if (selectedFilter.startsWith(QStringLiteral("GIF")))
            format = QStringLiteral("gif");
        else if (selectedFilter.startsWith(QStringLiteral("TIFF")))
            format = QStringLiteral("tiff");
        else
            format = QStringLiteral("bmp24");
        const QHash<QString, QString> extensions {
            { QStringLiteral("png"), QStringLiteral("png") },
            { QStringLiteral("jpeg"), QStringLiteral("jpg") },
            { QStringLiteral("gif"), QStringLiteral("gif") },
            { QStringLiteral("tiff"), QStringLiteral("tif") },
        };
        path += QLatin1Char('.') + extensions.value(format, QStringLiteral("bmp"));
    } else {
        // An explicit .png/.jpg extension wins over the selected type. For
        // .bmp keep the bit depth chosen in the filter list.
        const QString suffix = QFileInfo(path).suffix().toLower();
        if (suffix == QLatin1String("bmp")) {
            if (selectedFilter.startsWith(QStringLiteral("256")))
                format = QStringLiteral("bmp8");
            else if (selectedFilter.startsWith(QStringLiteral("16")))
                format = QStringLiteral("bmp4");
            else if (selectedFilter.startsWith(QStringLiteral("Monochrome")))
                format = QStringLiteral("bmp1");
            else
                format = QStringLiteral("bmp24");
        } else {
            format = formatFromPath(path);
        }
    }

    QString error;
    if (!saveImage(m_editor->document.image, path, format,
                   m_editor->document.dpiX, m_editor->document.dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save"), error);
        return false;
    }
    m_editor->document.filename = path;
    m_editor->document.dirty = false;
    RecentFiles().add(path);
    updateTitle();
    return true;
}

bool MainWindow::saveFileAsFormat(const QString &format)
{
    m_editor->toolCommitPending();
    const QHash<QString, QString> filters {
        { QStringLiteral("png"), QStringLiteral("PNG (*.png)") },
        { QStringLiteral("jpeg"), QStringLiteral("JPEG (*.jpg *.jpeg)") },
        { QStringLiteral("bmp24"), QStringLiteral("24-bit Bitmap (*.bmp)") },
        { QStringLiteral("bmp8"), QStringLiteral("256 Colour Bitmap (*.bmp)") },
        { QStringLiteral("bmp4"), QStringLiteral("16 Colour Bitmap (*.bmp)") },
        { QStringLiteral("bmp1"), QStringLiteral("Monochrome Bitmap (*.bmp)") },
        { QStringLiteral("gif"), QStringLiteral("GIF (*.gif)") },
        { QStringLiteral("tiff"), QStringLiteral("TIFF (*.tif *.tiff)") },
    };
    const QHash<QString, QString> extensions {
        { QStringLiteral("png"), QStringLiteral("png") },
        { QStringLiteral("jpeg"), QStringLiteral("jpg") },
        { QStringLiteral("bmp24"), QStringLiteral("bmp") },
        { QStringLiteral("bmp8"), QStringLiteral("bmp") },
        { QStringLiteral("bmp4"), QStringLiteral("bmp") },
        { QStringLiteral("bmp1"), QStringLiteral("bmp") },
        { QStringLiteral("gif"), QStringLiteral("gif") },
        { QStringLiteral("tiff"), QStringLiteral("tif") },
    };
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save as"), QString(),
                                               filters.value(format, QStringLiteral("All files (*)")));
    if (path.isEmpty())
        return false;
    if (QFileInfo(path).suffix().isEmpty())
        path += QLatin1Char('.') + extensions.value(format, QStringLiteral("png"));
    QString actualFormat = format;
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (!suffix.isEmpty() && !(suffix == QLatin1String("bmp") && format.startsWith(QLatin1String("bmp"))))
        actualFormat = formatFromPath(path);
    QString error;
    if (!saveImage(m_editor->document.image, path, actualFormat,
                   m_editor->document.dpiX, m_editor->document.dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save"), error);
        return false;
    }
    m_editor->document.filename = path;
    m_editor->document.dirty = false;
    RecentFiles().add(path);
    updateTitle();
    return true;
}

bool MainWindow::confirmDiscard()
{
    if (!m_editor->document.dirty)
        return true;
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Paint"),
        QStringLiteral("Do you want to save changes to %1?").arg(m_editor->title()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (answer == QMessageBox::Cancel)
        return false;
    if (answer == QMessageBox::Save)
        return saveFile();
    return true;
}

Qt::Edges MainWindow::resizeEdgesAt(const QPoint &globalPos) const
{
    Qt::Edges edges;
    if (!m_customFrame || isMaximized() || isFullScreen())
        return edges;
    const QPoint pos = mapFromGlobal(globalPos);
    constexpr int grip = 5;
    if (pos.x() < grip)
        edges |= Qt::LeftEdge;
    if (pos.x() >= width() - grip)
        edges |= Qt::RightEdge;
    if (pos.y() < grip)
        edges |= Qt::TopEdge;
    if (pos.y() >= height() - grip)
        edges |= Qt::BottomEdge;
    return edges;
}

void MainWindow::updateFrameMargins()
{
    const bool border = m_customFrame && !isMaximized() && !isFullScreen();
    setContentsMargins(border ? 1 : 0, border ? 1 : 0, border ? 1 : 0, border ? 1 : 0);
    update();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange || event->type() == QEvent::ActivationChange)
        updateFrameMargins();
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QMainWindow::paintEvent(event);
    if (!m_customFrame || isMaximized() || isFullScreen())
        return;
    QPainter p(this);
    const bool dark = palette().color(QPalette::Window).lightness() < 128;
    QColor border = dark ? QColor(0x45, 0x4B, 0x55) : QColor(0x9D, 0xA3, 0xAA);
    if (!isActiveWindow())
        border = dark ? QColor(0x3A, 0x3F, 0x47) : QColor(0xC4, 0xC7, 0xCB);
    p.setPen(border);
    p.drawRect(rect().adjusted(0, 0, -1, -1));
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Borderless window: resize from a thin band along the edges. The band
    // overlaps child widgets, so it is handled here before they see the event.
    if (m_customFrame) {
        // The application filter also sees events sent to the QWindow, which
        // gets every mouse move, even over widgets without mouse tracking.
        const bool ours = windowHandle() && watched == windowHandle();
        if (ours && (event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress)) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const Qt::Edges edges = mouse->buttons() == Qt::NoButton
                    || event->type() == QEvent::MouseButtonPress
                ? resizeEdgesAt(mouse->globalPosition().toPoint())
                : Qt::Edges();
            if (event->type() == QEvent::MouseButtonPress && edges
                && mouse->button() == Qt::LeftButton && windowHandle()
                && windowHandle()->startSystemResize(edges)) {
                return true;
            }
            if (event->type() == QEvent::MouseMove && mouse->buttons() == Qt::NoButton
                && edges != m_cursorEdges) {
                if (m_cursorEdges)
                    QGuiApplication::restoreOverrideCursor();
                m_cursorEdges = edges;
                if (edges) {
                    Qt::CursorShape shape = Qt::SizeAllCursor;
                    if (edges == (Qt::LeftEdge | Qt::TopEdge) || edges == (Qt::RightEdge | Qt::BottomEdge))
                        shape = Qt::SizeFDiagCursor;
                    else if (edges == (Qt::RightEdge | Qt::TopEdge) || edges == (Qt::LeftEdge | Qt::BottomEdge))
                        shape = Qt::SizeBDiagCursor;
                    else if (edges & (Qt::LeftEdge | Qt::RightEdge))
                        shape = Qt::SizeHorCursor;
                    else
                        shape = Qt::SizeVerCursor;
                    QGuiApplication::setOverrideCursor(shape);
                }
            }
        } else if (ours && event->type() == QEvent::Leave && m_cursorEdges) {
            QGuiApplication::restoreOverrideCursor();
            m_cursorEdges = Qt::Edges();
        }
    }

    // While a line edit has focus, let it keep every key: no ribbon shortcut
    // should steal typing or editing keys from the font/size fields.
    if (event->type() == QEvent::ShortcutOverride
        && qobject_cast<QLineEdit *>(QApplication::focusWidget())) {
        event->accept();
        return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscard()) {
        m_editor->state.bmpWidth = m_editor->document.width();
        m_editor->state.bmpHeight = m_editor->document.height();
        saveSettings(*m_editor);
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            openFile(url.toLocalFile());
            event->acceptProposedAction();
            return;
        }
    }
}

void MainWindow::updateTitle()
{
    setWindowTitle(m_editor->title());
}

void MainWindow::updateStatus()
{
    const Document &doc = m_editor->document;
    m_actions->get(ActionId::Undo)->setEnabled(m_editor->undoStack.undoCount() > 0);
    m_actions->get(ActionId::Redo)->setEnabled(m_editor->undoStack.redoCount() > 0);
    m_statusSize->setText(QStringLiteral("%1 \u00D7 %2px").arg(doc.width()).arg(doc.height()));
    if (m_editor->selection.active)
        m_statusSel->setText(QStringLiteral("%1 \u00D7 %2px")
                                 .arg(m_editor->selection.rect.width())
                                 .arg(m_editor->selection.rect.height()));
    else
        m_statusSel->clear();
    if (doc.filename.isEmpty()) {
        m_statusFile->clear();
    } else {
        const QFileInfo info(doc.filename);
        m_statusFile->setText(QStringLiteral("Size: %1")
                                 .arg(QLocale().formattedDataSize(info.size())));
    }
    m_statusZoom->setText(formatZoom(m_canvas->zoom()));
}

void MainWindow::copySelection()
{
    if (!m_editor->selection.active)
        return;
    const QImage image = selGetPixels(*m_editor);
    if (!image.isNull())
        m_clipboard->setImage(image);
}

void MainWindow::cutSelection()
{
    if (!m_editor->selection.active)
        return;
    copySelection();
    selDelete(*m_editor);
}

void MainWindow::pasteClipboard()
{
    QImage image = m_clipboard->image();
    if (image.isNull()) {
        const QList<QUrl> urls = m_clipboard->urls();
        if (!urls.isEmpty() && urls.first().isLocalFile()) {
            double dpiX = 96, dpiY = 96;
            QString error;
            loadImage(urls.first().toLocalFile(), &image, &dpiX, &dpiY, &error);
        }
    }
    if (image.isNull())
        return;

    QPoint at = m_canvas->viewInfo().visibleImageRect.topLeft().toPoint();
    at.setX(qMax(0, at.x()));
    at.setY(qMax(0, at.y()));
    const int needW = at.x() + image.width();
    const int needH = at.y() + image.height();
    if (needW > m_editor->document.width() || needH > m_editor->document.height())
        m_editor->setSize(qMax(needW, m_editor->document.width()),
                          qMax(needH, m_editor->document.height()));
    selFromImage(*m_editor, image, at.x(), at.y());
}

void MainWindow::pasteFromFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Paste from"), QString(),
        QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif *.tif *.tiff *.ico)"));
    if (path.isEmpty())
        return;
    QImage image;
    double dpiX = 96, dpiY = 96;
    QString error;
    if (!loadImage(path, &image, &dpiX, &dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Paste from"), error);
        return;
    }
    const QPoint at = m_canvas->viewInfo().visibleImageRect.topLeft().toPoint();
    selFromImage(*m_editor, image, qMax(0, at.x()), qMax(0, at.y()));
}

void MainWindow::sendEmail()
{
    if (m_editor->document.filename.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Send in e-mail"),
                                 QStringLiteral("Save the picture first."));
        return;
    }
    if (!PlatformServices::instance().sendEmail(m_editor->document.filename))
        QMessageBox::warning(this, QStringLiteral("Send in e-mail"),
                             QStringLiteral("No e-mail client is available."));
}

void MainWindow::scanImage()
{
    if (!PlatformServices::instance().canScan()) {
        QMessageBox::information(this, QStringLiteral("Scanner"),
                                 QStringLiteral("No scanner is available."));
        return;
    }
    if (!confirmDiscard())
        return;
    auto *watcher = new QFutureWatcher<QImage>(this);
    connect(watcher, &QFutureWatcher<QImage>::finished, this, [this, watcher] {
        const QImage image = watcher->result();
        watcher->deleteLater();
        if (image.isNull()) {
            QMessageBox::warning(this, QStringLiteral("Scanner"),
                                 QStringLiteral("Scanning failed."));
            return;
        }
        m_editor->toolCancel();
        m_editor->undoClear();
        m_editor->selection = Selection();
        m_editor->setImage(image);
        m_canvas->updateView();
    });
    watcher->setFuture(PlatformServices::instance().scan());
}

void MainWindow::setWallpaper(int mode)
{
    if (m_editor->document.filename.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Desktop background"),
                                 QStringLiteral("Save the picture first."));
        return;
    }
    const auto wm = mode == 1 ? WallpaperMode::Tile
        : mode == 2 ? WallpaperMode::Center : WallpaperMode::Fill;
    if (!PlatformServices::instance().setWallpaper(m_editor->document.filename, wm))
        QMessageBox::warning(this, QStringLiteral("Desktop background"),
                             QStringLiteral("Setting the wallpaper failed."));
}

void MainWindow::setTheme(int mode)
{
    m_editor->state.themeMode = ThemeMode(mode);
    m_actions->get(ActionId::ThemeAuto)->setChecked(mode == 0);
    m_actions->get(ActionId::ThemeLight)->setChecked(mode == 1);
    m_actions->get(ActionId::ThemeDark)->setChecked(mode == 2);
    refreshTheme();
}

void MainWindow::showCanvasContextMenu(QPointF)
{
    QMenu menu(this);
    menu.addAction(m_actions->get(ActionId::Cut));
    menu.addAction(m_actions->get(ActionId::Copy));
    menu.addAction(m_actions->get(ActionId::Paste));
    menu.addSeparator();
    menu.addAction(m_actions->get(ActionId::SelectAll));
    menu.addAction(m_actions->get(ActionId::InvertSelection));
    menu.addAction(m_actions->get(ActionId::DeleteSelection));
    menu.addSeparator();
    menu.addAction(m_actions->get(ActionId::Crop));
    menu.addAction(m_actions->get(ActionId::Resize));
    menu.addAction(m_actions->get(ActionId::InvertColors));
    menu.exec(QCursor::pos());
}

void MainWindow::updateZoomSlider(double zoom){
    if (!m_zoomSlider)
        return;
    m_updatingZoom = true;
    m_zoomSlider->setValue(int(std::lround(std::log2(zoom) * 10.0)));
    m_updatingZoom = false;
}

void MainWindow::toggleFullScreen()
{
    if (m_fullscreen) {
        m_fullscreen->close();
        return;
    }
    m_fullscreen = new FullScreenView(m_editor.get(), this);
    m_fullscreen->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_fullscreen, &QObject::destroyed, this, [this] { m_fullscreen = nullptr; });
    m_fullscreen->showFullScreen();
    m_fullscreen->setFocus();
}

void MainWindow::toggleThumbnail()
{
    if (m_thumbnail) {
        m_thumbnail->close();
        return;
    }
    m_thumbnail = new ThumbnailWindow(m_editor.get(), m_canvas, this);
    m_thumbnail->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_thumbnail, &QObject::destroyed, this, [this] { m_thumbnail = nullptr; });
    m_thumbnail->show();
}

void MainWindow::refreshTheme()
{
    if (auto *app = qobject_cast<QApplication *>(QCoreApplication::instance()))
        lp::applyTheme(*app, m_editor->state.themeMode);
}

} // namespace lp
