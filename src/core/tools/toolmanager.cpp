#include "toolmanager.h"

#include "editor.h"

#include <QPainter>

namespace lp {

ToolManager::ToolManager(Editor &editor)
    : m_editor(editor)
{
}

ToolManager::~ToolManager() = default;

void ToolManager::ensureTools()
{
    // Individual tools are registered by their own translation units.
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
    m_editor.state.previousTool = m_current;
    m_current = id;
    m_editor.state.tool = id;
    m_editor.notifyUiState();
    m_editor.notifyCursor();
}

void ToolManager::press(const PointerEvent &e)
{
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
    return 4;
}

int ToolManager::sizeValue(int index) const
{
    static const int sizes[4] = { 1, 3, 5, 8 };
    return sizes[qBound(0, index, 3)];
}

int ToolManager::currentSize() const
{
    return m_editor.state.sizePx[int(m_current)];
}

void ToolManager::sizeStep(int direction)
{
    const int n = sizeCount();
    int idx = 0;
    for (int i = 0; i < n; ++i) {
        if (sizeValue(i) == currentSize()) {
            idx = i;
            break;
        }
    }
    idx = qBound(0, idx + (direction > 0 ? 1 : -1), n - 1);
    setSize(sizeValue(idx));
}

void ToolManager::setSize(int px)
{
    m_editor.state.sizePx[int(m_current)] = px;
    m_editor.notifyUiState();
}

bool ToolManager::hasSize() const
{
    switch (m_current) {
    case ToolId::Pencil:
    case ToolId::Eraser:
    case ToolId::Brush:
    case ToolId::Shape:
        return true;
    default:
        return false;
    }
}

} // namespace lp
