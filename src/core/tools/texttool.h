// Text tool: QTextLayout-based editing box with selection, IME preedit and
// resize handles.
#pragma once

#include "tool.h"

#include <QFont>
#include <QPointF>
#include <QRectF>
#include <QString>

class QTextLayout;

namespace lp {

class TextTool : public Tool {
public:
    TextTool() = default;

    bool active() const { return m_active; }

    void press(const PointerEvent &e) override;
    void motion(const PointerEvent &e) override;
    void release(const PointerEvent &e) override;
    bool key(const KeyEvent &e) override;
    void inputMethod(const QString &commit, const QString &preedit) override;
    void cancel() override;
    void commitPending() override;
    void drawOverlay(QPainter &painter, const ViewTransform &view) override;
    CursorKind cursorAt(QPointF imagePos) override;

private:
    QFont textFont() const;
    void setupLayout(QTextLayout &layout) const;
    void layoutText(QTextLayout &layout) const;
    void fit();
    void redraw();
    void setActive(bool active);
    void commit();
    void insertText(const QString &text);
    void deleteSelection();
    int indexAt(QPointF pos) const;
    int verticalIndex(int direction) const;
    int previousIndex(int index) const;
    int nextIndex(int index) const;
    int handleAt(QPointF pos) const;
    QPointF handlePos(int handle) const;
    void renderText(QPainter &painter, bool withBackground) const;

    bool m_active = false;
    bool m_creating = false;
    bool m_draggingSelection = false;
    int m_handle = -1;
    QRectF m_rect;
    QRectF m_rect0;
    QPointF m_start;
    QString m_text;
    QString m_preedit;
    int m_cursor = 0;
    int m_anchor = 0;
};

} // namespace lp
