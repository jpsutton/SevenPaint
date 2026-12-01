// Full-screen picture viewer: black background, never enlarges, any input
// closes it.
#pragma once

#include <QWidget>

namespace lp {

class Editor;

class FullScreenView : public QWidget {
    Q_OBJECT
public:
    explicit FullScreenView(Editor *editor, QWidget *parent = nullptr);

signals:
    void closed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    Editor *m_editor = nullptr;
};

} // namespace lp
