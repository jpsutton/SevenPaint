// Main window: ribbon, canvas, status bar and document commands.
#pragma once

#include <QMainWindow>

#include <memory>

class QLabel;
class QMenu;
class QSlider;

namespace lp {

class Actions;
class CanvasView;
class Editor;
class FullScreenView;
class Ribbon;
class QtClipboardPort;
class ThumbnailWindow;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    Editor *editor() const { return m_editor.get(); }
    CanvasView *canvas() const { return m_canvas; }

    bool openFile(const QString &path);
    bool saveFile();
    bool saveFileAs();
    bool saveFileAsFormat(const QString &format);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void buildActions();
    void buildRibbon();
    void buildStatusBar();
    void connectEditor();
    void updateTitle();
    void updateStatus();
    void newDocument();
    bool confirmDiscard();
    void refreshTheme();
    void buildFileMenu();
    void buildQuickAccess();
    void copySelection();
    void cutSelection();
    void pasteClipboard();
    void pasteFromFile();
    void sendEmail();
    void scanImage();
    void setWallpaper(int mode);
    void setTheme(int mode);
    void toggleFullScreen();
    void toggleThumbnail();
    void updateZoomSlider(double zoom);
    void showCanvasContextMenu(QPointF imagePos);

    std::unique_ptr<Editor> m_editor;
    std::unique_ptr<Actions> m_actions;
    std::unique_ptr<QtClipboardPort> m_clipboard;
    CanvasView *m_canvas = nullptr;
    Ribbon *m_ribbon = nullptr;
    QLabel *m_statusPos = nullptr;
    QLabel *m_statusSel = nullptr;
    QLabel *m_statusSize = nullptr;
    QLabel *m_statusFile = nullptr;
    QLabel *m_statusZoom = nullptr;
    QSlider *m_zoomSlider = nullptr;
    QMenu *m_fileMenu = nullptr;
    ThumbnailWindow *m_thumbnail = nullptr;
    FullScreenView *m_fullscreen = nullptr;
    bool m_updatingZoom = false;
    bool m_customFrame = false;       // client-side decorations
    Qt::Edges m_cursorEdges;          // edges whose resize cursor is shown
    Qt::Edges resizeEdgesAt(const QPoint &globalPos) const;
    void updateFrameMargins();
};

} // namespace lp
