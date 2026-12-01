#include "toolmanager.h"

#include "editor.h"
#include "eraser.h"
#include "fill.h"
#include "pencil.h"
#include "picker.h"
#include "zoomtool.h"

#include "brushtool.h"
#include "texttool.h"

#include <QPainter>

#include "selecttool.h"
#include "shapetool.h"

namespace lp {

namespace {

// Size lists recovered from legacy tools.c tool_size_list().
constexpr int kPencilSizes[] = { 1, 2, 3, 4 };
constexpr int kBrushSizes[] = { 1, 3, 5, 8 };
constexpr int kCalligraphySizes[] = { 3, 5, 8, 10 };
constexpr int kAirbrushSizes[] = { 4, 8, 16, 24 };
constexpr int kMediaSizes[] = { 8, 16, 30, 40 };
constexpr int kNaturalPencilSizes[] = { 4, 6, 8, 10 };
constexpr int kEraserSizes[] = { 4, 6, 8, 10 };
constexpr int kShapeSizes[] = { 1, 3, 5, 8 };

const int *sizeList(const ToolState &state, ToolId tool, int *count)
{
    *count = 4;
    switch (tool) {
    case ToolId::Pencil:
        return kPencilSizes;
    case ToolId::Eraser:
        return kEraserSizes;
    case ToolId::Shape:
        return kShapeSizes;
    case ToolId::Brush:
        switch (state.brushKind) {
        case BrushKind::Regular:
            return kBrushSizes;
        case BrushKind::Calligraphy1:
        case BrushKind::Calligraphy2:
            return kCalligraphySizes;
        case BrushKind::Airbrush:
            return kAirbrushSizes;
        case BrushKind::NaturalPencil:
            return kNaturalPencilSizes;
        default:
            return kMediaSizes;
        }
    default:
        *count = 0;
        return nullptr;
    }
}

} // namespace

ToolManager::ToolManager(Editor &editor)
    : m_editor(editor)
{
    ensureTools();
}

ToolManager::~ToolManager() = default;

void ToolManager::ensureTools()
{
    auto &t = m_tools;
    t[size_t(int(ToolId::Pencil))] = makePencilTool();
    t[size_t(int(ToolId::Eraser))] = makeEraserTool();
    t[size_t(int(ToolId::Fill))] = makeFillTool();
    t[size_t(int(ToolId::Picker))] = makePickerTool();
    t[size_t(int(ToolId::Zoom))] = makeZoomTool();
    t[size_t(int(ToolId::Brush))] = makeBrushTool();
    t[size_t(int(ToolId::Text))] = std::make_unique<TextTool>();
    t[size_t(int(ToolId::SelectRect))] = std::make_unique<SelectTool>(SelectTool::Kind::Rect);
    t[size_t(int(ToolId::SelectFree))] = std::make_unique<SelectTool>(SelectTool::Kind::Free);
    t[size_t(int(ToolId::Shape))] = std::make_unique<ShapeTool>();
    for (auto &tool : t) {
        if (tool)
            tool->setEditor(&m_editor);
    }
}

Tool *ToolManager::currentTool() const
{
    const int i = int(m_current);
    if (i < 0 || i >= toolCount)
        return nullptr;
    return m_tools[size_t(i)].get();
}

void ToolManager::select(ToolId id)
{
    if (id == m_current || id == ToolId::Count)
        return;
    if (Tool *t = currentTool())
        t->commitPending();
    // Legacy tool_select(): switching to the picker remembers the tool we
    // came from; switching away from the picker keeps that remembered tool.
    if (id == ToolId::Picker)
        m_editor.state.previousTool = m_current;
    else if (m_current != ToolId::Picker)
        m_editor.state.previousTool = m_current;
    m_current = id;
    m_editor.state.tool = id;
    m_editor.notifyUiState();
    m_editor.notifyCursor();
    m_editor.requestRedraw();
}

void ToolManager::press(const PointerEvent &e)
{
    // A second mouse button during a drag cancels the drag (legacy canvas).
    if (m_activeButton != Button::None && e.button != Button::None
        && e.button != m_activeButton) {
        cancel();
        return;
    }
    if (m_activeButton == Button::None && e.button != Button::None)
        m_activeButton = e.button;
    if (Tool *t = currentTool())
        t->press(e);
}

void ToolManager::motion(const PointerEvent &e)
{
    if (Tool *t = currentTool())
        t->motion(e);
}

void ToolManager::release(const PointerEvent &e)
{
    if (Tool *t = currentTool())
        t->release(e);
    if (e.button == Button::None || e.button == m_activeButton)
        m_activeButton = Button::None;
}

bool ToolManager::key(const KeyEvent &e)
{
    if (Tool *t = currentTool())
        return t->key(e);
    return false;
}

void ToolManager::inputMethod(const QString &commit, const QString &preedit)
{
    if (Tool *t = currentTool())
        t->inputMethod(commit, preedit);
}

void ToolManager::cancel()
{
    if (Tool *t = currentTool())
        t->cancel();
    m_activeButton = Button::None;
}

void ToolManager::commitPending()
{
    if (Tool *t = currentTool())
        t->commitPending();
}

void ToolManager::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (Tool *t = currentTool())
        t->drawOverlay(painter, view);
}

CursorKind ToolManager::cursorAt(QPointF imagePos)
{
    if (Tool *t = currentTool())
        return t->cursorAt(imagePos);
    return CursorKind::Cross;
}

bool ToolManager::transformLive(SelOp op)
{
    if (Tool *t = currentTool())
        return t->transformLive(op);
    return false;
}

int ToolManager::sizeCount() const
{
    int n = 0;
    sizeList(m_editor.state, m_current, &n);
    return n;
}

int ToolManager::sizeValue(int index) const
{
    int n = 0;
    const int *sizes = sizeList(m_editor.state, m_current, &n);
    if (!sizes || n <= 0)
        return 0;
    return sizes[qBound(0, index, n - 1)];
}

int ToolManager::currentSize() const
{
    if (m_current == ToolId::Brush)
        return m_editor.state.brushSizePx[int(m_editor.state.brushKind)];
    return m_editor.state.sizePx[int(m_current)];
}

void ToolManager::sizeStep(int direction)
{
    if (!hasSize())
        return;
    setSize(currentSize() + (direction > 0 ? 1 : -1));
}

void ToolManager::setSize(int px)
{
    // CImgTool::SetStrokeWidth rejects >= 0x33.
    px = qBound(1, px, 50);
    if (m_current == ToolId::Brush)
        m_editor.state.brushSizePx[int(m_editor.state.brushKind)] = px;
    else
        m_editor.state.sizePx[int(m_current)] = px;
    if (auto *shape = dynamic_cast<ShapeTool *>(currentTool()))
        shape->refresh();
    m_editor.notifyUiState();
    m_editor.requestRedraw();
}

void ToolManager::settingsChanged()
{
    if (auto *shape = dynamic_cast<ShapeTool *>(currentTool()))
        shape->refresh();
    m_editor.requestRedraw();
}

bool ToolManager::hasSize() const
{
    return sizeCount() > 0;
}

} // namespace lp
