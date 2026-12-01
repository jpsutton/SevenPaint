// Diff-rectangle undo ring, 50 levels (CUndoBmObj).
#pragma once

#include "types.h"

#include <QImage>
#include <QList>
#include <QRect>

namespace lp {

class UndoStack {
public:
    UndoStack() = default;

    void begin(const QImage &image);     // snapshot at operation start
    void commit(const QImage &image);    // store the changed region
    void cancel();
    QImage takePending();               // hand the snapshot to another operation
    void pushFull(const QImage &before, const QImage &after);
    bool undo(QImage &image);
    bool redo(QImage &image);
    void clear();

    int undoCount() const { return int(m_undo.size()); }
    int redoCount() const { return int(m_redo.size()); }
    bool hasPending() const { return !m_pending.isNull(); }

private:
    struct Step {
        QRect rect;
        QImage before;
        QImage after;
        bool full = false;
    };

    void push(Step &&step);

    QImage m_pending;
    QList<Step> m_undo;
    QList<Step> m_redo;
};

} // namespace lp
