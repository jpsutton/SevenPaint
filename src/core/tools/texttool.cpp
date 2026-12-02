#include "texttool.h"

#include "core/clipboardport.h"
#include "core/editor.h"

#include <QFont>
#include <QPainter>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

#include <algorithm>

namespace lp {

namespace {
constexpr int kHandleSize = 5;
constexpr double kHandleHit = 5.0;

int clampIndex(int index, int length)
{
    return std::clamp(index, 0, length);
}
} // namespace

QFont TextTool::textFont() const
{
    QFont font(m_editor->state.fontFamily);
    font.setPixelSize(std::max(1, qRound(m_editor->state.fontSize * 96.0 / 72.0)));
    font.setBold(m_editor->state.bold);
    font.setItalic(m_editor->state.italic);
    font.setUnderline(m_editor->state.underline);
    font.setStrikeOut(m_editor->state.strike);
    return font;
}

void TextTool::setupLayout(QTextLayout &layout) const
{
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setAlignment(Qt::AlignLeft | Qt::AlignTop);
    layout.setTextOption(option);
}

void TextTool::layoutText(QTextLayout &layout) const
{
    layout.beginLayout();
    qreal height = 0;
    const qreal width = std::max(1.0, m_rect.width() - 4.0);
    while (true) {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(width);
        line.setPosition(QPointF(0, height));
        height += line.height();
    }
    layout.endLayout();
}

void TextTool::fit()
{
    if (!m_active)
        return;
    QTextLayout layout(m_text, textFont());
    setupLayout(layout);
    layoutText(layout);
    const qreal lineHeight = textFont().pixelSize() * 1.3;
    const qreal needed = std::max(layout.boundingRect().height(), lineHeight) + 4;
    if (m_rect.height() < needed)
        m_rect.setHeight(needed);
}

void TextTool::redraw()
{
    m_editor->requestRedraw();
}

void TextTool::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    m_editor->notifyTextEditing(active);
}

void TextTool::press(const PointerEvent &e)
{
    if (e.button != Button::Left && e.button != Button::Right)
        return;

    if (m_active) {
        const int handle = handleAt(e.imagePos);
        if (handle >= 0 && handle < 8) {
            m_handle = handle;
            m_rect0 = m_rect;
            m_start = e.imagePos;
            return;
        }
        if (handle == 8) {
            m_cursor = indexAt(e.imagePos);
            if (!(e.mods & Mod::Shift))
                m_anchor = m_cursor;
            m_draggingSelection = true;
            redraw();
            return;
        }
        commit();
        return;
    }

    if (e.button != Button::Left)
        return;
    setActive(true);
    m_rect = QRectF(e.imagePos, QSizeF(1, 1));
    m_rect0 = m_rect;
    m_start = e.imagePos;
    m_text.clear();
    m_preedit.clear();
    m_cursor = m_anchor = 0;
    m_creating = true;
    redraw();
}

void TextTool::motion(const PointerEvent &e)
{
    if (!m_active)
        return;

    if (m_handle >= 0) {
        const QPointF delta = e.imagePos - m_start;
        QRectF r = m_rect0;
        switch (m_handle) {
        case 0: r.setTopLeft(r.topLeft() + delta); break;
        case 1: r.setTop(r.top() + delta.y()); break;
        case 2: r.setTopRight(r.topRight() + delta); break;
        case 3: r.setRight(r.right() + delta.x()); break;
        case 4: r.setBottomRight(r.bottomRight() + delta); break;
        case 5: r.setBottom(r.bottom() + delta.y()); break;
        case 6: r.setBottomLeft(r.bottomLeft() + delta); break;
        case 7: r.setLeft(r.left() + delta.x()); break;
        default: break;
        }
        r = r.normalized();
        if (r.width() < 1)
            r.setWidth(1);
        if (r.height() < 1)
            r.setHeight(1);
        m_rect = r;
        fit();
        redraw();
        return;
    }

    if (m_creating) {
        QRectF r(m_start, e.imagePos);
        r = r.normalized();
        if (r.width() < 1)
            r.setWidth(1);
        if (r.height() < 1)
            r.setHeight(1);
        m_rect = r;
        fit();
        redraw();
        return;
    }

    if (m_draggingSelection) {
        m_cursor = indexAt(e.imagePos);
        redraw();
    }
}

void TextTool::release(const PointerEvent &)
{
    m_handle = -1;
    m_creating = false;
    m_draggingSelection = false;
    fit();
}

bool TextTool::key(const KeyEvent &e)
{
    if (!m_active)
        return false;

    const bool ctrl = e.mods & Mod::Control;
    const bool shift = e.mods & Mod::Shift;
    const bool alt = e.mods & Mod::Alt;
    const int length = m_text.size();

    switch (e.key) {
    case Key::Backspace:
        if (m_cursor != m_anchor) {
            deleteSelection();
        } else if (m_cursor > 0) {
            const int previous = previousIndex(m_cursor);
            m_text.remove(previous, m_cursor - previous);
            m_cursor = m_anchor = previous;
        }
        break;
    case Key::Delete:
        if (m_cursor != m_anchor) {
            deleteSelection();
        } else if (m_cursor < length) {
            const int next = nextIndex(m_cursor);
            m_text.remove(m_cursor, next - m_cursor);
            m_anchor = m_cursor;
        }
        break;
    case Key::Return:
        insertText(QStringLiteral("\n"));
        return true;
    case Key::Left:
        m_cursor = previousIndex(m_cursor);
        break;
    case Key::Right:
        m_cursor = nextIndex(m_cursor);
        break;
    case Key::Up:
        m_cursor = verticalIndex(-1);
        break;
    case Key::Down:
        m_cursor = verticalIndex(1);
        break;
    case Key::Home: {
        if (ctrl) {
            m_cursor = 0;
        } else {
            QTextLayout layout(m_text, textFont());
            setupLayout(layout);
            layoutText(layout);
            const QTextLine line = layout.lineForTextPosition(clampIndex(m_cursor, length));
            m_cursor = line.isValid() ? line.textStart() : 0;
        }
        break;
    }
    case Key::End: {
        if (ctrl) {
            m_cursor = length;
        } else {
            QTextLayout layout(m_text, textFont());
            setupLayout(layout);
            layoutText(layout);
            const QTextLine line = layout.lineForTextPosition(clampIndex(m_cursor, length));
            m_cursor = line.isValid() ? line.textStart() + line.textLength() : length;
        }
        break;
    }
    case Key::Escape:
        commit();
        return true;
    case Key::A:
        if (!ctrl) {
            if (!e.text.isEmpty()) {
                insertText(e.text);
                return true;
            }
            return false;
        }
        m_anchor = 0;
        m_cursor = length;
        redraw();
        return true;
    case Key::C:
    case Key::X:
        if (!ctrl) {
            if (!e.text.isEmpty()) {
                insertText(e.text);
                return true;
            }
            return false;
        }
        if (m_cursor != m_anchor && m_editor->clipboard()) {
            const int a = std::min(m_cursor, m_anchor);
            const int b = std::max(m_cursor, m_anchor);
            m_editor->clipboard()->setText(m_text.mid(a, b - a));
            if (e.key == Key::X)
                deleteSelection();
        }
        break;
    case Key::V:
        if (!ctrl) {
            if (!e.text.isEmpty()) {
                insertText(e.text);
                return true;
            }
            return false;
        }
        if (m_editor->clipboard())
            insertText(m_editor->clipboard()->text());
        return true;
    case Key::B:
    case Key::I:
    case Key::U:
        if (!ctrl) {
            if (!e.text.isEmpty()) {
                insertText(e.text);
                return true;
            }
            return false;
        }
        if (e.key == Key::B)
            m_editor->state.bold = !m_editor->state.bold;
        else if (e.key == Key::I)
            m_editor->state.italic = !m_editor->state.italic;
        else
            m_editor->state.underline = !m_editor->state.underline;
        m_editor->notifyUiState();
        fit();
        redraw();
        return true;
    default:
        if (!ctrl && !alt && !e.text.isEmpty()) {
            insertText(e.text);
            return true;
        }
        return false;
    }

    switch (e.key) {
    case Key::Left:
    case Key::Right:
    case Key::Up:
    case Key::Down:
    case Key::Home:
    case Key::End:
    case Key::Backspace:
    case Key::Delete:
        if (!shift)
            m_anchor = m_cursor;
        break;
    default:
        break;
    }
    fit();
    redraw();
    return true;
}

void TextTool::inputMethod(const QString &commitText, const QString &preedit)
{
    if (!m_active)
        return;
    if (!commitText.isEmpty())
        insertText(commitText);
    m_preedit = preedit;
    fit();
    redraw();
}

void TextTool::insertText(const QString &text)
{
    if (text.isEmpty())
        return;
    deleteSelection();
    m_text.insert(m_cursor, text);
    m_cursor += text.size();
    m_anchor = m_cursor;
    fit();
    redraw();
}

void TextTool::deleteSelection()
{
    const int a = std::min(m_cursor, m_anchor);
    const int b = std::max(m_cursor, m_anchor);
    if (a == b)
        return;
    m_text.remove(a, b - a);
    m_cursor = m_anchor = a;
    fit();
    redraw();
}

int TextTool::indexAt(QPointF pos) const
{
    QTextLayout layout(m_text, textFont());
    setupLayout(layout);
    layoutText(layout);
    const qreal y = pos.y() - m_rect.y() - 2;
    const qreal x = pos.x() - m_rect.x() - 2;
    for (int i = 0; i < layout.lineCount(); ++i) {
        const QTextLine line = layout.lineAt(i);
        if (y < line.y() + line.height() || i == layout.lineCount() - 1)
            return clampIndex(line.xToCursor(x), m_text.size());
    }
    return m_text.size();
}

int TextTool::verticalIndex(int direction) const
{
    QTextLayout layout(m_text, textFont());
    setupLayout(layout);
    layoutText(layout);
    const int cursor = clampIndex(m_cursor, m_text.size());
    int lineNumber = 0;
    QTextLine current = layout.lineForTextPosition(cursor);
    for (int i = 0; i < layout.lineCount(); ++i) {
        const QTextLine line = layout.lineAt(i);
        if (cursor >= line.textStart() && cursor <= line.textStart() + line.textLength()) {
            lineNumber = i;
            current = line;
            break;
        }
    }
    if (!current.isValid())
        return cursor;
    const qreal x = current.cursorToX(cursor);
    const int target = lineNumber + direction;
    if (target < 0 || target >= layout.lineCount())
        return cursor;
    return clampIndex(layout.lineAt(target).xToCursor(x), m_text.size());
}

int TextTool::previousIndex(int index) const
{
    if (index <= 0)
        return 0;
    --index;
    if (index > 0 && m_text[index].isLowSurrogate() && m_text[index - 1].isHighSurrogate())
        --index;
    return index;
}

int TextTool::nextIndex(int index) const
{
    if (index >= m_text.size())
        return m_text.size();
    ++index;
    if (index < m_text.size() && m_text[index].isLowSurrogate() && m_text[index - 1].isHighSurrogate())
        ++index;
    return index;
}

QPointF TextTool::handlePos(int handle) const
{
    const QRectF r = m_rect;
    switch (handle) {
    case 0: return r.topLeft();
    case 1: return QPointF(r.center().x(), r.top());
    case 2: return r.topRight();
    case 3: return QPointF(r.right(), r.center().y());
    case 4: return r.bottomRight();
    case 5: return QPointF(r.center().x(), r.bottom());
    case 6: return r.bottomLeft();
    case 7: return QPointF(r.left(), r.center().y());
    default: return r.center();
    }
}

int TextTool::handleAt(QPointF pos) const
{
    const double tolerance = kHandleHit / std::max(0.001, m_editor->view.transform.zoom);
    for (int i = 0; i < 8; ++i) {
        const QPointF h = handlePos(i);
        if (qAbs(pos.x() - h.x()) <= tolerance && qAbs(pos.y() - h.y()) <= tolerance)
            return i;
    }
    if (m_rect.contains(pos))
        return 8;
    return -1;
}

void TextTool::renderText(QPainter &painter, bool withBackground) const
{
    if (withBackground && m_editor->state.textOpaque) {
        painter.fillRect(m_rect, m_editor->state.color2.toQColor());
    }
    painter.save();
    painter.setClipRect(m_rect);
    QTextLayout layout(m_text, textFont());
    setupLayout(layout);
    layoutText(layout);
    painter.setPen(m_editor->state.color1.toQColor());
    layout.draw(&painter, QPointF(m_rect.x() + 2, m_rect.y() + 2));
    painter.restore();
}

void TextTool::drawOverlay(QPainter &painter, const ViewTransform &view)
{
    if (!m_active)
        return;

    painter.save();
    painter.translate(view.origin);
    painter.scale(view.zoom, view.zoom);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    if (m_editor->state.textOpaque)
        painter.fillRect(m_rect, m_editor->state.color2.toQColor());

    painter.save();
    painter.setClipRect(m_rect);
    QTextLayout layout(m_text, textFont());
    setupLayout(layout);
    layoutText(layout);
    const QPointF origin(m_rect.x() + 2, m_rect.y() + 2);
    // QTextLayout::draw uses the painter pen as text colour. The canvas
    // painter inherits the widget palette (light text in dark theme), so set it.
    painter.setPen(m_editor->state.color1.toQColor());
    if (m_cursor != m_anchor) {
        QTextLayout::FormatRange range;
        range.start = std::min(m_cursor, m_anchor);
        range.length = std::abs(m_cursor - m_anchor);
        range.format.setBackground(QColor(51, 115, 230, 90));
        layout.draw(&painter, origin, { range });
    } else {
        layout.draw(&painter, origin);
    }

    // IME preedit at the caret.
    if (!m_preedit.isEmpty()) {
        const QTextLine line = layout.lineForTextPosition(clampIndex(m_cursor, m_text.size()));
        if (line.isValid()) {
            const qreal x = line.cursorToX(m_cursor);
            const QPointF at(origin.x() + x, origin.y() + line.y());
            QFont f = textFont();
            f.setUnderline(true);
            painter.setFont(f);
            painter.setPen(m_editor->state.color1.toQColor());
            painter.drawText(at, m_preedit);
        }
    }

    const QTextLine caretLine = layout.lineForTextPosition(clampIndex(m_cursor, m_text.size()));
    if (caretLine.isValid()) {
        const qreal x = caretLine.cursorToX(m_cursor);
        painter.setPen(QPen(Qt::black, 1.0 / view.zoom));
        painter.drawLine(QPointF(origin.x() + x, origin.y() + caretLine.y()),
                         QPointF(origin.x() + x, origin.y() + caretLine.y() + caretLine.height()));
    }
    painter.restore();

    painter.setPen(QPen(QColor(0x20, 0x20, 0x20), 1.0 / view.zoom, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(m_rect);

    if (!m_creating) {
        painter.setPen(QPen(QColor(0x20, 0x20, 0x20), 1.0 / view.zoom));
        painter.setBrush(QColor(0xF0, 0xF0, 0xF0));
        const double size = kHandleSize / view.zoom;
        for (int i = 0; i < 8; ++i) {
            const QPointF h = handlePos(i);
            painter.drawRect(QRectF(h.x() - size / 2, h.y() - size / 2, size, size));
        }
    }
    painter.restore();
}

CursorKind TextTool::cursorAt(QPointF imagePos)
{
    if (!m_active)
        return CursorKind::Cross;
    const int handle = handleAt(imagePos);
    switch (handle) {
    case 0: case 4: return CursorKind::ResizeNWSE;
    case 2: case 6: return CursorKind::ResizeNESW;
    case 1: case 5: return CursorKind::ResizeNS;
    case 3: case 7: return CursorKind::ResizeEW;
    case 8: return CursorKind::IBeam;
    default: return CursorKind::Cross;
    }
}

void TextTool::cancel()
{
    if (!m_active)
        return;
    m_text.clear();
    m_preedit.clear();
    m_cursor = m_anchor = 0;
    m_rect = QRectF();
    setActive(false);
    redraw();
}

void TextTool::commitPending()
{
    commit();
}

void TextTool::commit()
{
    if (!m_active)
        return;
    if (!m_text.isEmpty()) {
        m_editor->undoBegin();
        QPainter painter(&m_editor->document.image);
        renderText(painter, true);
        painter.end();
        m_editor->undoCommit();
        m_editor->markDirty();
        m_editor->thumbnailDirty();
    }
    m_text.clear();
    m_preedit.clear();
    m_cursor = m_anchor = 0;
    m_rect = QRectF();
    m_handle = -1;
    setActive(false);
    redraw();
    m_editor->notifyUiState();
}

} // namespace lp
