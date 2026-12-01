#include "editor.h"

#include "imageops.h"
#include "palette.h"
#include "tools/toolmanager.h"

#include <QFileInfo>
#include <QImage>
#include <QPainter>

namespace lp {

Editor::Editor(QObject *parent)
    : QObject(parent)
    , m_tools(std::make_unique<ToolManager>(*this))
{
    // Defaults recovered from CPBApp::AddTools / the tool constructors.
    state.sizePx[int(ToolId::Pencil)] = 1;
    state.sizePx[int(ToolId::Eraser)] = 8;
    state.sizePx[int(ToolId::Shape)] = 1;
    state.sizePx[int(ToolId::Brush)] = 3;
    state.sizePx[int(ToolId::Fill)] = 1;
    state.sizePx[int(ToolId::Picker)] = 1;
    state.sizePx[int(ToolId::Zoom)] = 1;
    state.sizePx[int(ToolId::Text)] = 1;
    state.sizePx[int(ToolId::SelectRect)] = 1;
    state.sizePx[int(ToolId::SelectFree)] = 1;

    state.brushSizePx[int(BrushKind::Regular)] = 3;
    state.brushSizePx[int(BrushKind::Calligraphy1)] = 5;
    state.brushSizePx[int(BrushKind::Calligraphy2)] = 5;
    state.brushSizePx[int(BrushKind::Airbrush)] = 8;
    for (int i = int(BrushKind::Oil); i < brushCount; ++i)
        state.brushSizePx[i] = 16;
    state.brushSizePx[int(BrushKind::NaturalPencil)] = 6;
}

Editor::~Editor() = default;

void Editor::setImage(const QImage &image, const QString &filename)
{
    document.image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    document.filename = filename;
    document.dirty = false;
    emit imageSizeChanged();
    emit imageChanged(QRect());
    emit titleChanged();
    emit thumbnailDirty();
    emit statusChanged();
}

void Editor::rotate(int quarterTurns)
{
    if (document.image.isNull())
        return;
    undoBegin();
    document.image = rotateImage(document.image, quarterTurns);
    undoCommit();
    markDirty();
    emit imageSizeChanged();
    emit imageChanged(QRect());
    emit thumbnailDirty();
}

void Editor::flip(bool horizontal)
{
    if (document.image.isNull())
        return;
    undoBegin();
    document.image = flipImage(document.image, horizontal);
    undoCommit();
    markDirty();
    emit imageChanged(QRect());
    emit thumbnailDirty();
}

void Editor::invert()
{
    if (document.image.isNull())
        return;
    undoBegin();
    invertImage(document.image);
    undoCommit();
    markDirty();
    emit imageChanged(QRect());
    emit thumbnailDirty();
}

void Editor::crop()
{
    // Selection-aware crop is implemented with the selection module.
    notifyUiState();
}

void Editor::resizeSkew(double, double, double, double)
{
    notifyUiState();
}

void Editor::setSize(int w, int h)
{
    if (w <= 0 || h <= 0 || w > MaxImageDim || h > MaxImageDim)
        return;
    undoBegin();
    QImage next(w, h, QImage::Format_ARGB32_Premultiplied);
    next.fill(Qt::white);
    QPainter p(&next);
    p.drawImage(0, 0, document.image);
    p.end();
    document.image = next;
    undoCommit();
    markDirty();
    emit imageSizeChanged();
    emit imageChanged(QRect());
    emit thumbnailDirty();
}

void Editor::toMonochrome()
{
    document.monochrome = true;
    undoClear();
    emit uiStateChanged();
}

void Editor::undoBegin()
{
    undoStack.begin(document.image);
}

void Editor::undoCommit()
{
    undoStack.commit(document.image);
    emit uiStateChanged();
}

void Editor::undoCancel()
{
    undoStack.cancel();
}

void Editor::undoPushFull(const QImage &before)
{
    undoStack.pushFull(before, document.image);
    emit uiStateChanged();
}

void Editor::undo()
{
    if (undoStack.undo(document.image)) {
        emit imageSizeChanged();
        emit imageChanged(QRect());
        emit uiStateChanged();
        emit thumbnailDirty();
    }
}

void Editor::redo()
{
    if (undoStack.redo(document.image)) {
        emit imageSizeChanged();
        emit imageChanged(QRect());
        emit uiStateChanged();
        emit thumbnailDirty();
    }
}

void Editor::undoClear()
{
    undoStack.clear();
    emit uiStateChanged();
}

ToolManager &Editor::tools()
{
    return *m_tools;
}

const ToolManager &Editor::tools() const
{
    return *m_tools;
}

void Editor::toolSelect(ToolId id) { m_tools->select(id); }
void Editor::toolPress(const PointerEvent &e) { m_tools->press(e); }
void Editor::toolMotion(const PointerEvent &e) { m_tools->motion(e); }
void Editor::toolRelease(const PointerEvent &e) { m_tools->release(e); }
bool Editor::toolKey(const KeyEvent &e) { return m_tools->key(e); }
void Editor::toolInputMethod(const QString &commit, const QString &preedit)
{
    m_tools->inputMethod(commit, preedit);
}
void Editor::toolCancel() { m_tools->cancel(); }
void Editor::toolCommitPending() { m_tools->commitPending(); }

void Editor::setColor(int which, Rgb color)
{
    if (which == 2)
        state.color2 = color;
    else
        state.color1 = color;
    emit uiStateChanged();
}

void Editor::addCustomColor(Rgb color)
{
    lp::addCustomColor(state.custom, state.customCount, color);
    emit uiStateChanged();
}

QString Editor::title() const
{
    const QString name = document.filename.isEmpty()
        ? QStringLiteral("Untitled")
        : QFileInfo(document.filename).fileName();
    return QStringLiteral("%1 - Paint").arg(name);
}

void Editor::markDirty()
{
    if (!document.dirty) {
        document.dirty = true;
        emit titleChanged();
    }
}

void Editor::requestRedraw(const QRect &rect)
{
    emit imageChanged(rect);
}

void Editor::notifyUiState()
{
    emit uiStateChanged();
}

void Editor::notifyCursor()
{
    emit cursorChanged();
}

void Editor::notifyStatus()
{
    emit statusChanged();
}

void Editor::notifyTextEditing(bool active)
{
    emit textEditingChanged(active);
}

void Editor::raiseError(const QString &message)
{
    emit errorRaised(message);
}

void Editor::setZoom(double zoom, QPointF anchor)
{
    state.zoom = zoom;
    emit zoomRequested(zoom, anchor);
}

} // namespace lp
