// Horizontal/vertical rulers around the canvas.
#pragma once

#include <QWidget>

namespace lp {

class CanvasView;

class RulerWidget : public QWidget {
    Q_OBJECT
public:
    RulerWidget(Qt::Orientation orientation, CanvasView *canvas, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Qt::Orientation m_orientation;
    CanvasView *m_canvas = nullptr;
};

} // namespace lp
