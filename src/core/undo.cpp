#include "undo.h"

#include <QPainter>

#include <algorithm>

namespace lp {

void UndoStack::begin(const QImage &image)
{
    m_pending = image.copy();
}

void UndoStack::cancel()
{
    m_pending = QImage();
}

QImage UndoStack::takePending()
{
    const QImage pending = m_pending;
    m_pending = QImage();
    return pending;
}

void UndoStack::commit(const QImage &image)
{
    if (m_pending.isNull())
        return;
    if (m_pending.size() != image.size()) {
        push(Step { image.rect(), m_pending, image.copy(), true });
        m_pending = QImage();
        return;
    }

    const int w = image.width();
    const int h = image.height();
    int minX = w, minY = h, maxX = -1, maxY = -1;
    for (int y = 0; y < h; ++y) {
        const QRgb *a = reinterpret_cast<const QRgb *>(m_pending.constScanLine(y));
        const QRgb *b = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        if (std::equal(a, a + w, b))
            continue;
        if (y < minY)
            minY = y;
        maxY = y;
        for (int x = 0; x < w; ++x) {
            if (a[x] != b[x]) {
                minX = qMin(minX, x);
                break;
            }
        }
        for (int x = w - 1; x >= 0; --x) {
            if (a[x] != b[x]) {
                maxX = qMax(maxX, x);
                break;
            }
        }
    }
    if (maxX < 0) {
        m_pending = QImage();
        return;
    }

    const QRect r(minX, minY, maxX - minX + 1, maxY - minY + 1);
    push(Step { r, m_pending.copy(r), image.copy(r), false });
    m_pending = QImage();
}

void UndoStack::pushFull(const QImage &before, const QImage &after)
{
    push(Step { after.rect(), before.copy(), after.copy(), true });
}

void UndoStack::push(Step &&step)
{
    m_redo.clear();
    if (m_undo.size() == UndoLevels)
        m_undo.removeFirst();
    m_undo.append(std::move(step));
}

bool UndoStack::undo(QImage &image)
{
    if (m_undo.isEmpty())
        return false;
    Step s = m_undo.takeLast();
    if (s.full) {
        image = s.before;
    } else {
        QPainter p(&image);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.drawImage(s.rect.topLeft(), s.before);
    }
    m_redo.append(std::move(s));
    return true;
}

bool UndoStack::redo(QImage &image)
{
    if (m_redo.isEmpty())
        return false;
    Step s = m_redo.takeLast();
    if (s.full) {
        image = s.after;
    } else {
        QPainter p(&image);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.drawImage(s.rect.topLeft(), s.after);
    }
    m_undo.append(std::move(s));
    return true;
}

void UndoStack::clear()
{
    m_pending = QImage();
    m_undo.clear();
    m_redo.clear();
}

} // namespace lp
