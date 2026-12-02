#include "titlebar.h"

#include <QContextMenuEvent>
#include <QEnterEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QWindow>

#include <cmath>

namespace lp {

namespace {

constexpr int kCustomHeight = 30;
constexpr int kNativeHeight = 24;
constexpr int kButtonWidth = 46;

bool darkPalette(const QWidget *w)
{
    return w->palette().color(QPalette::Window).lightness() < 128;
}

QColor inkFor(const QWidget *w, bool active)
{
    if (!active)
        return darkPalette(w) ? QColor(0x80, 0x86, 0x8F) : QColor(0x8A, 0x8A, 0x8A);
    return darkPalette(w) ? QColor(0xE6, 0xE9, 0xEE) : QColor(0x1E, 0x1E, 0x1E);
}

} // namespace

// ---------------------------------------------------------------------------
// CaptionButton

CaptionButton::CaptionButton(Kind kind, QWidget *window, QWidget *parent)
    : QAbstractButton(parent)
    , m_kind(kind)
    , m_window(window)
{
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover, true);
    switch (kind) {
    case Kind::Minimize:
        setToolTip(QStringLiteral("Minimize"));
        connect(this, &QAbstractButton::clicked, window, &QWidget::showMinimized);
        break;
    case Kind::Maximize:
        setToolTip(QStringLiteral("Maximize"));
        connect(this, &QAbstractButton::clicked, window, [window] {
            if (window->isMaximized())
                window->showNormal();
            else
                window->showMaximized();
        });
        break;
    case Kind::Close:
        setToolTip(QStringLiteral("Close"));
        connect(this, &QAbstractButton::clicked, window, &QWidget::close);
        break;
    }
}

QSize CaptionButton::sizeHint() const
{
    return QSize(kButtonWidth, kCustomHeight);
}

void CaptionButton::enterEvent(QEnterEvent *event)
{
    update();
    QAbstractButton::enterEvent(event);
}

void CaptionButton::leaveEvent(QEvent *event)
{
    update();
    QAbstractButton::leaveEvent(event);
}

void CaptionButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const bool dark = darkPalette(this);
    const bool hover = underMouse();
    const bool pressed = isDown();
    const bool close = m_kind == Kind::Close;

    if (pressed)
        p.fillRect(rect(), close ? QColor(0xC8, 0x3C, 0x30)
                                 : (dark ? QColor(0x45, 0x49, 0x4F) : QColor(0xD0, 0xD0, 0xD0)));
    else if (hover)
        p.fillRect(rect(), close ? QColor(0xC4, 0x2B, 0x1C)
                                 : (dark ? QColor(0x3A, 0x3F, 0x47) : QColor(0xE9, 0xE9, 0xE9)));

    QColor ink = inkFor(this, m_window->isActiveWindow());
    if (close && (hover || pressed))
        ink = Qt::white;

    const qreal dpr = devicePixelRatioF();
    const qreal px = 1.0 / dpr;               // one device pixel
    const qreal cx = std::round(width() / 2.0 * dpr) / dpr;
    const qreal cy = std::round(height() / 2.0 * dpr) / dpr;
    const qreal h = 5.0;                       // half the 10 px glyph
    p.setPen(QPen(ink, 1.0));
    p.setBrush(Qt::NoBrush);
    switch (m_kind) {
    case Kind::Minimize:
        p.drawLine(QPointF(cx - h, cy + px / 2), QPointF(cx + h, cy + px / 2));
        break;
    case Kind::Maximize:
        if (m_window->isMaximized()) {
            p.drawRect(QRectF(cx - h + px / 2, cy - h + 2 + px / 2, 8, 8));
            p.drawLine(QPointF(cx - h + 2, cy - h + px / 2), QPointF(cx + h + px / 2, cy - h + px / 2));
            p.drawLine(QPointF(cx + h + px / 2, cy - h), QPointF(cx + h + px / 2, cy + h - 2));
        } else {
            p.drawRect(QRectF(cx - h + px / 2, cy - h + px / 2, 10, 10));
        }
        break;
    case Kind::Close:
        p.setRenderHint(QPainter::Antialiasing, true);
        p.drawLine(QPointF(cx - h, cy - h), QPointF(cx + h, cy + h));
        p.drawLine(QPointF(cx + h, cy - h), QPointF(cx - h, cy + h));
        break;
    }
}

// ---------------------------------------------------------------------------
// TitleBar

TitleBar::TitleBar(QWidget *window, QWidget *quickAccess, bool customDecorations, QWidget *parent)
    : QWidget(parent)
    , m_window(window)
    , m_custom(customDecorations)
{
    setObjectName(QStringLiteral("titleBar"));
    setFixedHeight(m_custom ? kCustomHeight : kNativeHeight);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(7, 0, 0, 0);
    layout->setSpacing(4);

    m_icon = new QLabel(this);
    m_icon->setPixmap(QIcon(QStringLiteral(":/app.svg")).pixmap(16, 16));
    m_icon->installEventFilter(this);
    layout->addWidget(m_icon, 0, Qt::AlignVCenter);

    if (quickAccess) {
        quickAccess->setParent(this);
        layout->addWidget(quickAccess, 0, Qt::AlignVCenter);
    }

    auto *separator = new QFrame(this);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Plain);
    separator->setStyleSheet(QStringLiteral("color: rgba(128, 128, 128, 90);"));
    separator->setFixedSize(9, 16);
    separator->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_separator = separator;
    layout->addWidget(separator, 0, Qt::AlignVCenter);

    m_title = new QLabel(this);
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(m_title, 1, Qt::AlignVCenter);

    for (CaptionButton::Kind kind : { CaptionButton::Kind::Minimize, CaptionButton::Kind::Maximize,
                                      CaptionButton::Kind::Close }) {
        auto *button = new CaptionButton(kind, window, this);
        button->setFixedSize(kButtonWidth, kCustomHeight);
        layout->addWidget(button, 0, Qt::AlignTop);
        m_buttons.append(button);
    }

    if (!m_custom) {
        layout->addStretch(1);
        m_separator->hide();
        m_title->hide();
        for (CaptionButton *button : m_buttons)
            button->hide();
    }

    m_window->installEventFilter(this);
    updateTitle();
}

void TitleBar::updateTitle()
{
    m_title->setText(m_window->windowTitle());
    QPalette pal = m_title->palette();
    pal.setColor(QPalette::WindowText, inkFor(this, m_window->isActiveWindow()));
    m_title->setPalette(pal);
    for (CaptionButton *button : m_buttons) {
        if (button == m_buttons.value(1))
            button->setToolTip(m_window->isMaximized() ? QStringLiteral("Restore Down")
                                                       : QStringLiteral("Maximize"));
        button->update();
    }
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window) {
        switch (event->type()) {
        case QEvent::WindowTitleChange:
        case QEvent::WindowStateChange:
        case QEvent::ActivationChange:
        case QEvent::PaletteChange:
            updateTitle();
            break;
        default:
            break;
        }
    } else if (watched == m_icon && m_custom && event->type() == QEvent::MouseButtonPress) {
        showWindowMenu(m_icon->mapToGlobal(QPoint(0, height() - m_icon->y())));
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBar::toggleMaximized()
{
    if (m_window->isMaximized())
        m_window->showNormal();
    else
        m_window->showMaximized();
}

void TitleBar::showWindowMenu(const QPoint &globalPos)
{
    QMenu menu(this);
    const bool maximized = m_window->isMaximized();
    QAction *restore = menu.addAction(QStringLiteral("Restore"), m_window, [this] { m_window->showNormal(); });
    restore->setEnabled(maximized);
    menu.addAction(QStringLiteral("Minimize"), m_window, &QWidget::showMinimized);
    QAction *maximize = menu.addAction(QStringLiteral("Maximize"), m_window, &QWidget::showMaximized);
    maximize->setEnabled(!maximized);
    menu.addSeparator();
    QAction *close = menu.addAction(QStringLiteral("Close"), m_window, &QWidget::close);
    close->setShortcut(QKeySequence(QStringLiteral("Alt+F4")));
    menu.exec(globalPos);
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    if (!m_custom || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    QWindow *handle = m_window->windowHandle();
    if (handle && handle->startSystemMove()) {
        event->accept();
        return;
    }
    // Platform without system move: track the drag ourselves.
    m_manualDrag = true;
    m_dragOffset = event->globalPosition().toPoint() - m_window->frameGeometry().topLeft();
    event->accept();
}

void TitleBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_manualDrag && (event->buttons() & Qt::LeftButton)) {
        m_window->move(event->globalPosition().toPoint() - m_dragOffset);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void TitleBar::mouseReleaseEvent(QMouseEvent *event)
{
    m_manualDrag = false;
    QWidget::mouseReleaseEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (m_custom && event->button() == Qt::LeftButton) {
        toggleMaximized();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void TitleBar::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_custom) {
        showWindowMenu(event->globalPos());
        event->accept();
        return;
    }
    QWidget::contextMenuEvent(event);
}

void TitleBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), darkPalette(this) ? QColor(0x26, 0x2A, 0x30) : QColor(Qt::white));
}

} // namespace lp
