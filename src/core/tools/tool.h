// Abstract tool contract. Tools are owned by ToolManager and receive input in
// image coordinates, never Qt event types.
#pragma once

#include "input.h"
#include "types.h"

#include <QPainter>
#include <QPointF>
#include <QString>

namespace lp {

class Editor;

class Tool {
public:
    virtual ~Tool() = default;

    void setEditor(Editor *editor) { m_editor = editor; }
    Editor *editor() const { return m_editor; }

    virtual void press(const PointerEvent &) {}
    virtual void motion(const PointerEvent &) {}
    virtual void release(const PointerEvent &) {}
    virtual bool key(const KeyEvent &) { return false; }
    virtual void inputMethod(const QString &commit, const QString &preedit)
    {
        Q_UNUSED(commit);
        Q_UNUSED(preedit);
    }
    virtual void cancel() {}
    virtual void commitPending() {}
    virtual void drawOverlay(QPainter &, const ViewTransform &) {}
    virtual CursorKind cursorAt(QPointF imagePos)
    {
        Q_UNUSED(imagePos);
        return CursorKind::Cross;
    }
    virtual bool transformLive(SelOp)
    {
        return false;
    }

protected:
    Editor *m_editor = nullptr;
};

} // namespace lp
