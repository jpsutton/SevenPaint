#include "mainwindow.h"

#include "actions.h"
#include "canvasview.h"
#include "clipboard.h"
#include "core/appinfo.h"
#include "core/editor.h"
#include "core/io/imageio.h"
#include "core/recent.h"
#include "core/settings.h"
#include "core/tools/toolmanager.h"
#include "ribbon/ribbon.h"
#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QScreen>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>

namespace lp {

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_editor(std::make_unique<Editor>())
    , m_actions(std::make_unique<Actions>())
{
    setWindowTitle(QStringLiteral("Untitled - Paint"));
    resize(1000, 700);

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
    add(A::SaveAs, QStringLiteral("Save as"));
    add(A::Exit, QStringLiteral("Exit"));
    add(A::Undo, QStringLiteral("Undo"), QKeySequence::Undo);
    add(A::Redo, QStringLiteral("Redo"), QKeySequence::Redo);
    add(A::Cut, QStringLiteral("Cut"), QKeySequence::Cut);
    add(A::Copy, QStringLiteral("Copy"), QKeySequence::Copy);
    add(A::Paste, QStringLiteral("Paste"), QKeySequence::Paste);
    add(A::SelectAll, QStringLiteral("Select all"), QKeySequence::SelectAll);
    add(A::InvertColors, QStringLiteral("Invert colours"), QKeySequence(QStringLiteral("Ctrl+Shift+I")));
    add(A::ShowRulers, QStringLiteral("Rulers"), QKeySequence(QStringLiteral("Ctrl+R")));
    add(A::ShowGrid, QStringLiteral("Gridlines"), QKeySequence(QStringLiteral("Ctrl+G")));
    add(A::ZoomIn, QStringLiteral("Zoom in"), QKeySequence(QStringLiteral("Ctrl+PageUp")));
    add(A::ZoomOut, QStringLiteral("Zoom out"), QKeySequence(QStringLiteral("Ctrl+PageDown")));
    add(A::FullScreen, QStringLiteral("Full screen"), QKeySequence(Qt::Key_F11));

    connect(m_actions->get(A::New), &QAction::triggered, this, &MainWindow::newDocument);
    connect(m_actions->get(A::Open), &QAction::triggered, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Open"), QString(),
            QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif *.tif *.tiff *.ico *.svg);;All files (*)"));
        if (!path.isEmpty())
            openFile(path);
    });
    connect(m_actions->get(A::Save), &QAction::triggered, this, &MainWindow::saveFile);
    connect(m_actions->get(A::SaveAs), &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(m_actions->get(A::Exit), &QAction::triggered, this, &MainWindow::close);
    connect(m_actions->get(A::Undo), &QAction::triggered, m_editor.get(), &Editor::undo);
    connect(m_actions->get(A::Redo), &QAction::triggered, m_editor.get(), &Editor::redo);
    connect(m_actions->get(A::InvertColors), &QAction::triggered, m_editor.get(), &Editor::invert);
    connect(m_actions->get(A::ShowRulers), &QAction::toggled, m_editor.get(), [this](bool on) {
        m_editor->state.showRulers = on;
        m_editor->notifyUiState();
    });
    connect(m_actions->get(A::ShowGrid), &QAction::toggled, m_editor.get(), [this](bool on) {
        m_editor->state.showGrid = on;
        m_canvas->viewport()->update();
    });
    connect(m_actions->get(A::ZoomIn), &QAction::triggered, this, [this] { m_canvas->zoomStep(1); });
    connect(m_actions->get(A::ZoomOut), &QAction::triggered, this, [this] { m_canvas->zoomStep(-1); });

    for (A a : { A::ShowRulers, A::ShowGrid }) {
        m_actions->get(a)->setCheckable(true);
    }

    addAction(m_actions->get(A::New));
    addAction(m_actions->get(A::Open));
    addAction(m_actions->get(A::Save));
    addAction(m_actions->get(A::Undo));
    addAction(m_actions->get(A::Redo));
}

void MainWindow::buildRibbon()
{
    RibbonTab *home = m_ribbon->addTab(QStringLiteral("Home"));
    RibbonGroup *file = home->addGroup(QStringLiteral("File"));
    file->addWidget(bigButton(QStringLiteral("New")));
    file->addWidget(bigButton(QStringLiteral("Open")));
    file->addWidget(bigButton(QStringLiteral("Save")));

    RibbonGroup *tools = home->addGroup(QStringLiteral("Tools"));
    tools->addWidget(smallButton(QStringLiteral("Pencil")));
    tools->addWidget(smallButton(QStringLiteral("Eraser")));
    tools->addWidget(smallButton(QStringLiteral("Fill")));

    RibbonTab *view = m_ribbon->addTab(QStringLiteral("View"));
    RibbonGroup *zoom = view->addGroup(QStringLiteral("Zoom"));
    zoom->addWidget(smallButton(QStringLiteral("Zoom in")));
    zoom->addWidget(smallButton(QStringLiteral("Zoom out")));

    m_ribbon->setCurrentTab(0);
}

void MainWindow::buildStatusBar()
{
    m_statusPos = new QLabel(QStringLiteral("0, 0"), this);
    m_statusSel = new QLabel(QString(), this);
    m_statusSize = new QLabel(QString(), this);
    m_statusFile = new QLabel(QString(), this);
    m_statusZoom = new QLabel(QStringLiteral("100%"), this);
    statusBar()->addPermanentWidget(m_statusPos);
    statusBar()->addPermanentWidget(m_statusSel);
    statusBar()->addPermanentWidget(m_statusSize);
    statusBar()->addPermanentWidget(m_statusFile);
    statusBar()->addPermanentWidget(m_statusZoom);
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
    connect(m_canvas, &CanvasView::zoomChanged, this, [this](double zoom) {
        m_statusZoom->setText(QStringLiteral("%1%").arg(zoom * 100.0, 0, 'f', 1));
    });
}

void MainWindow::newDocument()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    QSize available = screen ? screen->availableGeometry().size() : QSize(1024, 768);
    int width = qMax(320, int(available.width() * 0.8) - 60);
    int height = qMax(240, int(available.height() * 0.8) - 230);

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
    updateTitle();
    return true;
}

bool MainWindow::saveFileAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save as"), QString(),
        QStringLiteral("PNG (*.png);;JPEG (*.jpg *.jpeg);;24-bit Bitmap (*.bmp);;GIF (*.gif);;TIFF (*.tif *.tiff)"));
    if (path.isEmpty())
        return false;
    QString error;
    if (!saveImage(m_editor->document.image, path, formatFromPath(path),
                   m_editor->document.dpiX, m_editor->document.dpiY, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save"), error);
        return false;
    }
    m_editor->document.filename = path;
    m_editor->document.dirty = false;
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

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmDiscard()) {
        saveSettings(*m_editor);
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::updateTitle()
{
    setWindowTitle(m_editor->title());
}

void MainWindow::updateStatus()
{
    const Document &doc = m_editor->document;
    m_statusSize->setText(QStringLiteral("%1 x %2").arg(doc.width()).arg(doc.height()));
    m_statusFile->setText(doc.filename.isEmpty() ? QStringLiteral("Unsaved")
                                                : QFileInfo(doc.filename).fileName());
    m_statusZoom->setText(QStringLiteral("%1%").arg(m_canvas->zoom() * 100.0, 0, 'f', 1));
}

void MainWindow::refreshTheme()
{
    if (auto *app = qobject_cast<QApplication *>(QCoreApplication::instance()))
        lp::applyTheme(*app, m_editor->state.themeMode);
}

} // namespace lp
