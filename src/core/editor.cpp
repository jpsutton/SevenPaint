#include "editor.h"

#include "imageops.h"
#include "palette.h"
#include "tools/toolmanager.h"

#include <QFileInfo>
#include <QImage>
#include <QPainter>

#include <cmath>
#include <numbers>

namespace lp {

namespace {

// Legacy replace_image_with_undo: the whole image is replaced, so the undo
// step is always a full-image step.
void replaceImageWithUndo(Editor &ed, const QImage &next)
{
    const QImage before = ed.document.image.copy();
    ed.document.image = next;
    ed.imageSizeChanged();
    ed.imageChanged(QRect());
    ed.thumbnailDirty();
    ed.statusChanged();
    ed.undoPushFull(before);
    ed.markDirty();
}

} // namespace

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
    document.monochrome = false;
    document.dpiX = 96.0;
    document.dpiY = 96.0;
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
    const SelOp op = quarterTurns == 1 ? SelOp::RotateRight
        : quarterTurns == 3             ? SelOp::RotateLeft
                                       : SelOp::Rotate180;
    if (tools().transformLive(op))
        return;
    if (!selection.active)
        toolCommitPending();
    if (selection.active) {
        selApplyTransform(*this, op);
        return;
    }
    replaceImageWithUndo(*this, rotateImage(document.image, quarterTurns));
}

void Editor::flip(bool horizontal)
{
    if (document.image.isNull())
        return;
    const SelOp op = horizontal ? SelOp::FlipH : SelOp::FlipV;
    if (tools().transformLive(op))
        return;
    if (!selection.active)
        toolCommitPending();
    if (selection.active) {
        selApplyTransform(*this, op);
        return;
    }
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
    if (!selection.active)
        toolCommitPending();
    if (selection.active) {
        selApplyTransform(*this, SelOp::Invert);
        return;
    }
    undoBegin();
    invertImage(document.image);
    undoCommit();
    markDirty();
    emit imageChanged(QRect());
    emit thumbnailDirty();
}

void Editor::crop()
{
    if (document.image.isNull() || !selection.active)
        return;
    if (!selection.floating)
        selLift(*this);
    const QImage pixels = selGetPixels(*this);
    // The canvas becomes the selection; the non-selected part of a free-form
    // selection is filled with colour 2.
    QImage next = newImage(pixels.width(), pixels.height(), state.color2);
    {
        QPainter p(&next);
        p.drawImage(0, 0, pixels);
    }
    selClear(*this, false);
    // The undo snapshot must be the image before the hole was cut.
    QImage before = undoStack.takePending();
    if (before.isNull())
        before = document.image.copy();
    document.image = next;
    imageSizeChanged();
    imageChanged(QRect());
    thumbnailDirty();
    statusChanged();
    undoPushFull(before);
    markDirty();
}

void Editor::resizeSkew(double sxPercent, double syPercent,
                        double skewXDeg, double skewYDeg)
{
    if (document.image.isNull())
        return;
    if (!selection.active)
        toolCommitPending();
    if (selection.active) {
        if (!selection.floating)
            selLift(*this);
        const QImage pixels = selGetPixels(*this);
        const int nw = qMax(1, int(std::lround(selection.rect.width() * sxPercent / 100.0)));
        const int nh = qMax(1, int(std::lround(selection.rect.height() * syPercent / 100.0)));
        const double th = std::tan(skewXDeg * std::numbers::pi / 180.0);
        const double tv = std::tan(skewYDeg * std::numbers::pi / 180.0);
        if (nw + int(std::ceil(std::fabs(th) * nh)) > MaxImageDim
            || nh + int(std::ceil(std::fabs(tv) * nw)) > MaxImageDim) {
            raiseError(QStringLiteral("The image is too large. Choose smaller values."));
            return;
        }
        const QImage next = stretchSkewImage(pixels, nw, nh, skewXDeg, skewYDeg,
                                            state.color2, true);
        selection.pixels = next;
        selection.mask = QImage();
        selection.rect.setSize(next.size());
        requestRedraw();
        return;
    }
    const int nw = qMax(1, int(std::lround(document.width() * sxPercent / 100.0)));
    const int nh = qMax(1, int(std::lround(document.height() * syPercent / 100.0)));
    const double th = std::tan(skewXDeg * std::numbers::pi / 180.0);
    const double tv = std::tan(skewYDeg * std::numbers::pi / 180.0);
    if (nw > MaxImageDim || nh > MaxImageDim
        || nw + int(std::ceil(std::fabs(th) * nh)) > MaxImageDim
        || nh + int(std::ceil(std::fabs(tv) * nw)) > MaxImageDim) {
        raiseError(QStringLiteral("The image is too large. Choose smaller values."));
        return;
    }
    replaceImageWithUndo(*this, stretchSkewImage(document.image, nw, nh, skewXDeg,
                                                skewYDeg, state.color2, false));
}

void Editor::setSize(int w, int h)
{
    if (w <= 0 || h <= 0 || w > MaxImageDim || h > MaxImageDim)
        return;
    toolCommitPending();
    if (w == document.width() && h == document.height())
        return;
    replaceImageWithUndo(*this, resizeCanvasImage(document.image, w, h, state.color2));
}

void Editor::toMonochrome()
{
    if (document.image.isNull())
        return;
    monochromeImage(document.image);
    undoClear();  // the dialog warns that this cannot be undone
    document.monochrome = true;
    markDirty();
    imageChanged(QRect());
    thumbnailDirty();
    statusChanged();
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
    toolCommitPending();
    if (undoStack.undo(document.image)) {
        markDirty();
        emit imageSizeChanged();
        emit imageChanged(QRect());
        emit uiStateChanged();
        emit thumbnailDirty();
    }
}

void Editor::redo()
{
    toolCommitPending();
    if (undoStack.redo(document.image)) {
        markDirty();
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
    m_tools->settingsChanged();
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
