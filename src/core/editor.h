// Editor: the headless application state. It owns the document, tool state,
// selection and undo history, and turns UI callbacks into signals.
#pragma once

#include "clipboardport.h"
#include "document.h"
#include "input.h"
#include "selection.h"
#include "toolstate.h"
#include "undo.h"

#include <QObject>
#include <QRect>
#include <QString>

#include <memory>

namespace lp {

class ToolManager;

class Editor : public QObject {
    Q_OBJECT

public:
    explicit Editor(QObject *parent = nullptr);
    ~Editor() override;

    Document document;
    ToolState state;
    Selection selection;
    UndoStack undoStack;
    ViewInfo view;

    // ---- image operations ------------------------------------------------
    void setImage(const QImage &image, const QString &filename = QString());
    void rotate(int quarterTurns);
    void flip(bool horizontal);
    void invert();
    void crop();
    void resizeSkew(double sxPercent, double syPercent,
                    double skewXDeg, double skewYDeg);
    void setSize(int w, int h);
    void toMonochrome();

    // ---- undo ------------------------------------------------------------
    void undoBegin();
    void undoCommit();
    void undoCancel();
    void undoPushFull(const QImage &before);
    void undo();
    void redo();
    void undoClear();

    // ---- tools -----------------------------------------------------------
    ToolManager &tools();
    const ToolManager &tools() const;
    void toolSelect(ToolId id);
    void toolPress(const PointerEvent &e);
    void toolMotion(const PointerEvent &e);
    void toolRelease(const PointerEvent &e);
    bool toolKey(const KeyEvent &e);
    void toolInputMethod(const QString &commit, const QString &preedit);
    void toolCancel();
    void toolCommitPending();

    // ---- colours ---------------------------------------------------------
    void setColor(int which, Rgb color);
    void addCustomColor(Rgb color);

    // ---- clipboard -------------------------------------------------------
    void setClipboard(ClipboardPort *clipboard) { m_clipboard = clipboard; }
    ClipboardPort *clipboard() const { return m_clipboard; }

    // ---- notifications ---------------------------------------------------
    QString title() const;
    void markDirty();
    void requestRedraw(const QRect &rect = QRect());
    void notifyUiState();
    void notifyCursor();
    void notifyStatus();
    void notifyTextEditing(bool active);
    void raiseError(const QString &message);
    void setZoom(double zoom, QPointF anchor = QPointF(-1, -1));

signals:
    void imageChanged(QRect rect);       // empty rect = whole image
    void imageSizeChanged();
    void uiStateChanged();
    void statusChanged();
    void titleChanged();
    void textEditingChanged(bool active);
    void cursorChanged();
    void contextMenuRequested(QPointF imagePos);
    void zoomRequested(double zoom, QPointF anchor);
    void errorRaised(QString message);
    void thumbnailDirty();

private:
    std::unique_ptr<ToolManager> m_tools;
    ClipboardPort *m_clipboard = nullptr;
};

} // namespace lp
