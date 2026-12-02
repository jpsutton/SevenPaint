// The legacy developer self-test as a reusable scripted sequence.
//
// Ported from the legacy GTK self-test: it drives the real Editor and ToolManager
// code paths with no window and no GTK types. The test in
// tst_selftest_sequence.cpp and the SEVENPAINT_SELFTEST hook in the app both run
// it, so the sequence is exercised exactly as a user would exercise it.
#pragma once

#include "core/editor.h"
#include "core/imageops.h"
#include "core/selection.h"
#include "core/tools/toolmanager.h"
#include "core/types.h"

#include <QColor>
#include <QDebug>
#include <QDir>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QPointF>
#include <QString>

#include <functional>

namespace selftest {

struct SnapshotInfo {
    int index = 0;
    QString name;
    QImage image;
    int undoCount = 0;
    int redoCount = 0;
};

using SnapshotFn = std::function<void(const SnapshotInfo &)>;

inline lp::PointerEvent pointer(QPointF pos, lp::Button button = lp::Button::Left,
                                lp::Mods mods = {}, int clickCount = 1)
{
    lp::PointerEvent e;
    e.imagePos = pos;
    e.button = button;
    e.mods = mods;
    e.clickCount = clickCount;
    return e;
}

// Port of draw_test_pattern(): white canvas, red rectangle, green circle and
// text, recorded as one undo step.
inline void drawTestPattern(lp::Editor &ed)
{
    ed.undoBegin();
    {
        QPainter painter(&ed.document.image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(ed.document.image.rect(), Qt::white);
        painter.fillRect(QRectF(20, 20, 80, 50), QColor::fromRgbF(0.93, 0.11, 0.14));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor::fromRgbF(0.13, 0.69, 0.30));
        painter.drawEllipse(QPointF(160, 60), 35, 35);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(Qt::black);
        QFont font = painter.font();
        font.setPixelSize(28);
        painter.setFont(font);
        painter.drawText(QPointF(20, 120), QStringLiteral("Paint F"));
    }
    ed.undoCommit();
    ed.requestRedraw();
}

// Port of snap(): commit any live tool state, write the PNG and report the
// image plus the undo/redo depth.
inline void snapshotStep(lp::Editor &ed, const QString &outDir, int index,
                         const QString &name, const SnapshotFn &fn)
{
    ed.toolCommitPending();
    const QImage image = ed.document.image.copy();
    QString path = name;
    if (!outDir.isEmpty()) {
        QDir dir(outDir);
        dir.mkpath(QStringLiteral("."));
        path = dir.filePath(QStringLiteral("%1-%2.png")
                                .arg(index, 2, 10, QLatin1Char('0'))
                                .arg(name));
        image.save(path);
    }
    qInfo("selftest: %s %dx%d undo=%d redo=%d", qPrintable(path), image.width(),
          image.height(), ed.undoStack.undoCount(), ed.undoStack.redoCount());
    if (fn)
        fn(SnapshotInfo { index, name, image, ed.undoStack.undoCount(),
                          ed.undoStack.redoCount() });
}

// Port of select_rect(): drag a rectangular selection.
inline void selectRect(lp::Editor &ed, int x, int y, int w, int h)
{
    ed.toolSelect(lp::ToolId::SelectRect);
    ed.toolPress(pointer(QPointF(x, y)));
    ed.toolMotion(pointer(QPointF(x + w, y + h), lp::Button::Left));
    ed.toolRelease(pointer(QPointF(x + w, y + h)));
}

// The operation part of the legacy sequence (steps 01 onwards). The caller
// supplies the starting image; the tests start from the legacy pattern golden
// so that pixel-exact steps can be compared exactly.
inline void runOperationSequence(lp::Editor &ed, const QString &outDir,
                                 const SnapshotFn &fn, int firstIndex = 1)
{
    int step = firstIndex;
    const auto snap = [&](const QString &name) {
        snapshotStep(ed, outDir, step++, name, fn);
    };

    selectRect(ed, 10, 10, 100, 70);
    ed.rotate(1);   // rotate the selection
    snap(QStringLiteral("sel-rot90"));
    ed.undo();
    snap(QStringLiteral("undo-sel-rot"));

    selectRect(ed, 10, 10, 100, 70);
    ed.resizeSkew(50, 50, 20, 0);   // resize and skew the selection
    snap(QStringLiteral("sel-resize-skew"));
    ed.undo();

    ed.flip(true);
    snap(QStringLiteral("flip-h"));
    ed.flip(false);
    snap(QStringLiteral("flip-v"));
    ed.undo();
    ed.undo();
    snap(QStringLiteral("undo-flips"));

    ed.invert();
    snap(QStringLiteral("invert"));
    ed.undo();

    ed.rotate(1);
    snap(QStringLiteral("rot-right"));
    ed.undo();
    snap(QStringLiteral("undo-rot"));
    ed.redo();
    snap(QStringLiteral("redo-rot"));
    ed.undo();

    ed.resizeSkew(150, 100, 0, 15);
    snap(QStringLiteral("resize-skew-v"));
    ed.undo();

    selectRect(ed, 120, 20, 80, 80);
    ed.crop();
    snap(QStringLiteral("crop"));
    ed.undo();
    snap(QStringLiteral("undo-crop"));

    ed.setSize(300, 200);
    snap(QStringLiteral("canvas-grow"));
    ed.undo();

    // Free-form selection with a transparent background, moved by keyboard.
    ed.toolSelect(lp::ToolId::SelectFree);
    ed.toolPress(pointer(QPointF(20, 20)));
    const QPointF lasso[] = { { 110, 15 }, { 110, 80 }, { 60, 100 }, { 15, 70 }, { 20, 20 } };
    for (const QPointF &p : lasso)
        ed.toolMotion(pointer(p, lp::Button::Left));
    ed.toolRelease(pointer(QPointF(20, 20)));
    ed.state.transparentSelection = true;
    lp::KeyEvent right;
    right.key = lp::Key::Right;
    for (int i = 0; i < 30; ++i)
        ed.toolKey(right);
    snap(QStringLiteral("freeform-moved"));
    ed.state.transparentSelection = false;
    ed.undo();

    // Select all + delete, then undo.
    lp::selSelectAll(ed);
    lp::selDelete(ed);
    snap(QStringLiteral("deleted"));
    ed.undo();
    snap(QStringLiteral("undo-delete"));

    // Pasting a surface bigger than the canvas grows it.
    lp::selFromImage(ed, lp::newImage(300, 60, lp::Rgb(0.2, 0.4, 0.9)), 0, 0);
    snap(QStringLiteral("paste-grow"));

    // Every shape, outline and fill.
    ed.setImage(lp::newImage(560, 220, lp::Rgb(1, 1, 1)));
    ed.undoClear();
    ed.toolSelect(lp::ToolId::Shape);
    ed.state.fill = lp::MediaKind::Solid;
    ed.state.outline = lp::MediaKind::Solid;
    ed.state.sizePx[int(lp::ToolId::Shape)] = 3;
    ed.state.color1 = lp::Rgb(0.25, 0.28, 0.8);
    ed.state.color2 = lp::Rgb(1, 0.95, 0);
    for (int k = int(lp::ShapeKind::Oval); k < int(lp::ShapeKind::Count); ++k) {
        if (k == int(lp::ShapeKind::Polygon))
            continue;
        ed.state.shapeKind = lp::ShapeKind(k);
        const int i = k - int(lp::ShapeKind::Oval);
        const int x = 10 + (i % 7) * 78;
        const int y = 10 + (i / 7) * 70;
        ed.toolPress(pointer(QPointF(x, y)));
        ed.toolMotion(pointer(QPointF(x + 60, y + 55), lp::Button::Left));
        ed.toolRelease(pointer(QPointF(x + 60, y + 55)));
        ed.toolCommitPending();
    }
    snap(QStringLiteral("all-shapes"));

    // Every outline medium on a star.
    ed.setImage(lp::newImage(560, 100, lp::Rgb(1, 1, 1)));
    ed.state.shapeKind = lp::ShapeKind::Star5;
    ed.state.fill = lp::MediaKind::None;
    ed.state.sizePx[int(lp::ToolId::Shape)] = 5;
    for (int m = int(lp::MediaKind::Solid); m < int(lp::MediaKind::Count); ++m) {
        ed.state.outline = lp::MediaKind(m);
        const int x = 10 + (m - 1) * 90;
        ed.toolPress(pointer(QPointF(x, 10)));
        ed.toolMotion(pointer(QPointF(x + 80, 90), lp::Button::Left));
        ed.toolRelease(pointer(QPointF(x + 80, 90)));
        ed.toolCommitPending();
    }
    snap(QStringLiteral("outline-media"));

    // Every fill medium, drawn over the outlines.
    for (int m = int(lp::MediaKind::Solid); m < int(lp::MediaKind::Count); ++m) {
        ed.state.fill = lp::MediaKind(m);
        ed.state.outline = lp::MediaKind::None;
        const int x = 10 + (m - 1) * 90;
        ed.toolPress(pointer(QPointF(x, 10)));
        ed.toolMotion(pointer(QPointF(x + 80, 90), lp::Button::Left));
        ed.toolRelease(pointer(QPointF(x + 80, 90)));
        ed.toolCommitPending();
    }
    snap(QStringLiteral("fill-media"));
}

// The complete legacy run(): draw the pattern, then every operation.
inline void runFullSequence(lp::Editor &ed, const QString &outDir, const SnapshotFn &fn)
{
    ed.setImage(lp::newImage(240, 160, lp::Rgb(1, 1, 1)));
    drawTestPattern(ed);
    snapshotStep(ed, outDir, 0, QStringLiteral("pattern"), fn);
    runOperationSequence(ed, outDir, fn, 1);
}

// The same run starting from a given pattern image instead of drawing it. The
// drawn pattern has text, which each platform's fonts render differently; a
// fixed start keeps the whole run comparable across platforms.
inline void runSequenceFrom(lp::Editor &ed, const QImage &pattern, const QString &outDir,
                            const SnapshotFn &fn)
{
    ed.setImage(pattern.convertToFormat(QImage::Format_ARGB32_Premultiplied));
    ed.undoClear();
    snapshotStep(ed, outDir, 0, QStringLiteral("pattern"), fn);
    runOperationSequence(ed, outDir, fn, 1);
}

} // namespace selftest
