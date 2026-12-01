// Floating thumbnail navigator.
#pragma once

#include <QWidget>

namespace lp {

class CanvasView;
class Editor;

class ThumbnailWindow : public QWidget {
    Q_OBJECT
public:
    ThumbnailWindow(Editor *editor, CanvasView *canvas, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QRect imageRect() const;
    QRect visibleRect() const;
    void scrollTo(const QPoint &widgetPos);

    Editor *m_editor = nullptr;
    CanvasView *m_canvas = nullptr;
};

} // namespace lp
