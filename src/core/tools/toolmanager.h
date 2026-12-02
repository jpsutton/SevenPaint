// Owns every Tool instance and dispatches input to the active one.
#pragma once

#include "input.h"
#include "tool.h"
#include "types.h"

#include <array>
#include <memory>

class QPainter;

namespace lp {

class Editor;

class ToolManager {
public:
    explicit ToolManager(Editor &editor);
    ~ToolManager();

    void select(ToolId id);
    ToolId current() const { return m_current; }
    Tool *currentTool() const;

    void press(const PointerEvent &e);
    void motion(const PointerEvent &e);
    void release(const PointerEvent &e);
    bool key(const KeyEvent &e);
    void inputMethod(const QString &commit, const QString &preedit);
    void cancel();
    void commitPending();

    void drawOverlay(QPainter &painter, const ViewTransform &view);
    CursorKind cursorAt(QPointF imagePos);
    bool transformLive(SelOp op);

    int sizeCount() const;
    int sizeValue(int index) const;
    int currentSize() const;
    void sizeStep(int direction);
    void setSize(int px);
    bool hasSize() const;
    void settingsChanged();

private:
    void ensureTools();

    Editor &m_editor;
    ToolId m_current = ToolId::Pencil;
    Button m_activeButton = Button::None;
    std::array<std::unique_ptr<Tool>, toolCount> m_tools;
};

} // namespace lp
