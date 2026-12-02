// Client-side window title bar modelled on Paint's: app icon, quick access
// toolbar, title and the minimize / maximize / close caption buttons.
// Moving and resizing are delegated to the window manager through
// QWindow::startSystemMove/startSystemResize, so snapping and tiling keep
// working on Wayland and X11.
#pragma once

#include <QAbstractButton>
#include <QWidget>

class QLabel;

namespace lp {

class CaptionButton : public QAbstractButton {
    Q_OBJECT
public:
    enum class Kind { Minimize, Maximize, Close };
    CaptionButton(Kind kind, QWidget *window, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    Kind m_kind;
    QWidget *m_window = nullptr;
};

class TitleBar : public QWidget {
    Q_OBJECT
public:
    // `quickAccess` is placed after the app icon. With `customDecorations`
    // off the bar only hosts the quick access toolbar under a native frame.
    TitleBar(QWidget *window, QWidget *quickAccess, bool customDecorations,
             QWidget *parent = nullptr);

    bool customDecorations() const { return m_custom; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void toggleMaximized();
    void showWindowMenu(const QPoint &globalPos);
    void updateTitle();

    QWidget *m_window = nullptr;
    bool m_custom = false;
    QLabel *m_icon = nullptr;
    QLabel *m_title = nullptr;
    QWidget *m_separator = nullptr;
    QList<CaptionButton *> m_buttons;
    QPoint m_dragOffset;   // fallback move when the platform cannot move us
    bool m_manualDrag = false;
};

} // namespace lp
