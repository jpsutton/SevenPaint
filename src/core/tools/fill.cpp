#include "fill.h"

#include "editor.h"
#include "imageops.h"

#include <QRgb>

#include <cmath>
#include <utility>
#include <vector>

namespace lp {

namespace {

// Port of legacy flood_fill(). Returns true when at least one pixel changed.
bool floodFill(QImage &image, int sx, int sy, QRgb color)
{
    const int w = image.width();
    const int h = image.height();
    if (sx < 0 || sy < 0 || sx >= w || sy >= h)
        return false;

    QRgb *const base = reinterpret_cast<QRgb *>(image.bits());
    const int stride = image.bytesPerLine() / int(sizeof(QRgb));
    const QRgb target = base[sy * stride + sx];
    if (target == color)
        return false;

    std::vector<std::pair<int, int>> stack;
    stack.emplace_back(sx, sy);
    while (!stack.empty()) {
        const auto [x, y] = stack.back();
        stack.pop_back();
        QRgb *row = base + y * stride;
        if (row[x] != target)
            continue;
        int l = x;
        int r = x;
        while (l > 0 && row[l - 1] == target)
            --l;
        while (r < w - 1 && row[r + 1] == target)
            ++r;
        for (int i = l; i <= r; ++i)
            row[i] = color;
        for (int dy = -1; dy <= 1; dy += 2) {
            const int ny = y + dy;
            if (ny < 0 || ny >= h)
                continue;
            QRgb *nrow = base + ny * stride;
            bool in = false;
            for (int i = l; i <= r; ++i) {
                if (nrow[i] == target) {
                    if (!in) {
                        stack.emplace_back(i, ny);
                        in = true;
                    }
                } else {
                    in = false;
                }
            }
        }
    }
    return true;
}

} // namespace

void FillTool::press(const PointerEvent &e)
{
    Editor *ed = editor();
    if (!ed || ed->document.image.isNull() || e.clickCount == 2)
        return;
    const int x = int(std::floor(e.imagePos.x()));
    const int y = int(std::floor(e.imagePos.y()));
    const Rgb c = e.button == Button::Right ? ed->state.color2 : ed->state.color1;
    ed->undoBegin();
    const bool changed = floodFill(ed->document.image, x, y, rgbToPx(c));
    ed->undoCommit();
    if (changed) {
        ed->requestRedraw();
        ed->thumbnailDirty();
    }
}

CursorKind FillTool::cursorAt(QPointF)
{
    return CursorKind::Fill;
}

std::unique_ptr<Tool> makeFillTool()
{
    return std::make_unique<FillTool>();
}

} // namespace lp
