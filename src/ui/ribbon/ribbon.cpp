#include "ribbon.h"

#include <QAction>
#include <QEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStackedWidget>
#include <QStyleOption>
#include <QTabBar>
#include <QVBoxLayout>

#include <algorithm>

namespace lp {

namespace {

// Scenic ribbon colours. Light values match Paint on Windows 7; dark values
// are a Linux addition that keeps the same contrast relationships.
struct RibbonColors {
    QColor text, disabledText, caption, separator;
    QColor hoverBorder, hoverTop, hoverBottom;
    QColor checkedBorder, checkedTop, checkedBottom;
    QColor pressedBorder, pressedTop, pressedBottom;
    QColor rowBackground, bodyTop, bodyBottom, bodyBorder;
    QColor tabBorder;
};

bool isDark(const QWidget *w)
{
    return w->palette().color(QPalette::Window).lightness() < 128;
}

const RibbonColors &colorsFor(const QWidget *w)
{
    static const RibbonColors light {
        QColor(0x26, 0x26, 0x26), QColor(0xA6, 0xA6, 0xA6), QColor(0x4F, 0x5B, 0x6B),
        QColor(0xDF, 0xE2, 0xE6),
        QColor(0xA8, 0xCB, 0xEF), QColor(0xF6, 0xFB, 0xFF), QColor(0xE1, 0xEE, 0xFB),
        QColor(0x7E, 0xA4, 0xD4), QColor(0xE4, 0xEF, 0xFC), QColor(0xC6, 0xDC, 0xF5),
        QColor(0x6C, 0x93, 0xC5), QColor(0xC4, 0xDA, 0xF2), QColor(0xB2, 0xCE, 0xEE),
        QColor(0xFF, 0xFF, 0xFF), QColor(0xFF, 0xFF, 0xFF), QColor(0xF3, 0xF5, 0xF8),
        QColor(0xDA, 0xDB, 0xDC),
        QColor(0xDA, 0xDB, 0xDC),
    };
    static const RibbonColors dark {
        QColor(0xE6, 0xE9, 0xEE), QColor(0x6E, 0x73, 0x7A), QColor(0x9F, 0xB0, 0xC8),
        QColor(0x3B, 0x40, 0x48),
        QColor(0x4A, 0x6E, 0x9A), QColor(0x33, 0x3E, 0x4B), QColor(0x2B, 0x35, 0x41),
        QColor(0x5C, 0x86, 0xBC), QColor(0x30, 0x48, 0x63), QColor(0x29, 0x40, 0x5A),
        QColor(0x6E, 0x98, 0xCF), QColor(0x36, 0x52, 0x7A), QColor(0x2F, 0x4A, 0x70),
        QColor(0x26, 0x2A, 0x30), QColor(0x30, 0x34, 0x3B), QColor(0x2A, 0x2E, 0x34),
        QColor(0x45, 0x4B, 0x55),
        QColor(0x45, 0x4B, 0x55),
    };
    return isDark(w) ? dark : light;
}

void paintFrame(QPainter &p, const QRectF &r, const QColor &border,
                const QColor &top, const QColor &bottom)
{
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, top);
    g.setColorAt(1, bottom);
    p.setPen(border);
    p.setBrush(g);
    p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), 2, 2);
}

void paintArrow(QPainter &p, const QPointF &centre, const QColor &color)
{
    QPainterPath arrow;
    arrow.moveTo(centre.x() - 3, centre.y() - 1.5);
    arrow.lineTo(centre.x() + 3, centre.y() - 1.5);
    arrow.lineTo(centre.x(), centre.y() + 1.5);
    arrow.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPath(arrow);
}

constexpr int kLargeIcon = 32;
constexpr int kSmallIcon = 16;
constexpr int kLargeIconTop = 3;

// Blue "File" tab of the Windows 7 ribbon.
class FileButton : public QToolButton {
public:
    explicit FileButton(QWidget *parent)
        : QToolButton(parent)
    {
        setObjectName(QStringLiteral("fileButton"));
        setText(QStringLiteral("File"));
        setPopupMode(QToolButton::InstantPopup);
        setCursor(Qt::ArrowCursor);
    }

    QSize sizeHint() const override
    {
        return QSize(fontMetrics().horizontalAdvance(text()) + 34, 23);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, 0);
        QColor top(0x2B, 0x7B, 0xD3), bottom(0x19, 0x5F, 0xB7), border(0x16, 0x55, 0xA6);
        if (isDown() || (menu() && menu()->isVisible())) {
            top = QColor(0x1A, 0x5F, 0xB5);
            bottom = QColor(0x14, 0x52, 0x9F);
        } else if (underMouse()) {
            top = QColor(0x3B, 0x8B, 0xE0);
            bottom = QColor(0x22, 0x6C, 0xC4);
        }
        QPainterPath shape;
        shape.moveTo(r.left(), r.bottom());
        shape.lineTo(r.left(), r.top() + 2);
        shape.quadTo(r.left(), r.top(), r.left() + 2, r.top());
        shape.lineTo(r.right() - 2, r.top());
        shape.quadTo(r.right(), r.top(), r.right(), r.top() + 2);
        shape.lineTo(r.right(), r.bottom());
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        p.setPen(border);
        p.setBrush(g);
        p.drawPath(shape);
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, text());
    }

    void enterEvent(QEnterEvent *e) override
    {
        update();
        QToolButton::enterEvent(e);
    }
    void leaveEvent(QEvent *e) override
    {
        update();
        QToolButton::leaveEvent(e);
    }
};

// Minimise-ribbon chevron and the round blue help button on the tab row.
QIcon chevronIcon(bool up)
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor(0x5C, 0x6E, 0x86), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (up)
        p.drawPolyline(QPolygonF({ QPointF(4.5, 10), QPointF(8, 6.5), QPointF(11.5, 10) }));
    else
        p.drawPolyline(QPolygonF({ QPointF(4.5, 6.5), QPointF(8, 10), QPointF(11.5, 6.5) }));
    return QIcon(pm);
}

QIcon helpIcon()
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRadialGradient g(QPointF(13, 11), 16);
    g.setColorAt(0, QColor(0x4A, 0x9B, 0xF0));
    g.setColorAt(1, QColor(0x14, 0x5C, 0xB8));
    p.setPen(QPen(QColor(0x12, 0x4E, 0x9C), 1.5));
    p.setBrush(g);
    p.drawEllipse(QRectF(2, 2, 28, 28));
    QFont f = p.font();
    f.setBold(true);
    f.setPixelSize(20);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(QRectF(2, 1, 28, 28), Qt::AlignCenter, QStringLiteral("?"));
    pm.setDevicePixelRatio(2.0);
    return QIcon(pm);
}

} // namespace

// ---------------------------------------------------------------------------
// RibbonButton

RibbonButton::RibbonButton(Kind kind, const QString &label, QWidget *parent)
    : QToolButton(parent)
    , m_kind(kind)
    , m_label(label)
{
    setAutoRaise(true);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    setToolTip(QString(label).replace(QLatin1Char('\n'), QLatin1Char(' ')));
    setIconSize(kind == Kind::Large ? QSize(kLargeIcon, kLargeIcon)
                                    : QSize(kSmallIcon, kSmallIcon));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void RibbonButton::setLabel(const QString &label)
{
    m_label = label;
    updateGeometry();
    update();
}

void RibbonButton::setSplitMenu(QMenu *menu)
{
    m_splitMenu = menu;
    updateGeometry();
    update();
}

void RibbonButton::setDropDownMenu(QMenu *menu)
{
    setMenu(menu);
    setPopupMode(QToolButton::InstantPopup);
    updateGeometry();
    update();
}

bool RibbonButton::hasArrow() const
{
    return m_splitMenu || menu();
}

QSize RibbonButton::sizeHint() const
{
    const QFontMetrics fm = fontMetrics();
    switch (m_kind) {
    case Kind::Large: {
        int textWidth = 0;
        for (const QString &line : m_label.split(QLatin1Char('\n')))
            textWidth = std::max(textWidth, fm.horizontalAdvance(line));
        const int width = std::max({ kLargeIcon + 8, textWidth + 10, 40 });
        return QSize(width, RibbonBodyHeight - 2);
    }
    case Kind::Small: {
        int width = 3 + iconSize().width() + 5;
        if (!m_label.isEmpty())
            width += fm.horizontalAdvance(m_label) + 4;
        if (hasArrow())
            width += 10;
        return QSize(width, RibbonSmallHeight);
    }
    case Kind::IconOnly:
        break;
    }
    return QSize(iconSize().width() + 6, iconSize().height() + 6);
}

QSize RibbonButton::minimumSizeHint() const
{
    return sizeHint();
}

QRect RibbonButton::actionPartRect() const
{
    if (m_kind == Kind::Large)
        return QRect(0, 0, width(), kLargeIconTop + kLargeIcon + 3);
    return QRect(0, 0, width() - 11, height());
}

bool RibbonButton::inMenuPart(const QPoint &pos) const
{
    return m_splitMenu && !actionPartRect().contains(pos);
}

void RibbonButton::popupMenu(QMenu *menu)
{
    m_menuOpen = true;
    setDown(true);
    update();
    menu->exec(mapToGlobal(QPoint(0, height())));
    m_menuOpen = false;
    setDown(false);
    update();
}

void RibbonButton::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && inMenuPart(event->position().toPoint())) {
        popupMenu(m_splitMenu);
        return;
    }
    QToolButton::mousePressEvent(event);
}

void RibbonButton::mouseMoveEvent(QMouseEvent *event)
{
    const bool menuPart = inMenuPart(event->position().toPoint());
    if (menuPart != m_hoverMenuPart) {
        m_hoverMenuPart = menuPart;
        update();
    }
    QToolButton::mouseMoveEvent(event);
}

void RibbonButton::enterEvent(QEnterEvent *event)
{
    m_hoverMenuPart = inMenuPart(event->position().toPoint());
    update();
    QToolButton::enterEvent(event);
}

void RibbonButton::leaveEvent(QEvent *event)
{
    m_hoverMenuPart = false;
    update();
    QToolButton::leaveEvent(event);
}

void RibbonButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const RibbonColors &c = colorsFor(this);
    const bool enabled = isEnabled();
    const bool hover = enabled && underMouse();
    const bool down = enabled && (isDown() || m_menuOpen);
    const QRectF frame = QRectF(rect()).adjusted(0, 0, 0, 0);

    if (down) {
        paintFrame(p, frame, c.pressedBorder, c.pressedTop, c.pressedBottom);
    } else if (isChecked()) {
        paintFrame(p, frame, c.checkedBorder,
                   hover ? c.pressedTop : c.checkedTop,
                   hover ? c.pressedBottom : c.checkedBottom);
    } else if (hover) {
        paintFrame(p, frame, c.hoverBorder, c.hoverTop, c.hoverBottom);
        if (m_splitMenu) {
            // Emphasise the half under the mouse, separated by a hairline.
            const QRectF part = m_hoverMenuPart
                ? QRectF(rect()).adjusted(0, actionPartRect().height(), 0, 0)
                : QRectF(actionPartRect());
            paintFrame(p, part, c.hoverBorder, c.checkedTop, c.checkedBottom);
        }
    }

    const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
    const QIcon::State state = isChecked() ? QIcon::On : QIcon::Off;
    const QColor textColor = enabled ? c.text : c.disabledText;
    p.setPen(textColor);
    const QFontMetrics fm = fontMetrics();

    switch (m_kind) {
    case Kind::Large: {
        const QPixmap pm = icon().pixmap(iconSize(), devicePixelRatioF(), mode, state);
        const QSize logical = pm.deviceIndependentSize().toSize();
        p.drawPixmap(QPoint((width() - logical.width()) / 2,
                            kLargeIconTop + (kLargeIcon - logical.height()) / 2), pm);
        int y = kLargeIconTop + kLargeIcon + 2;
        const QStringList lines = m_label.split(QLatin1Char('\n'));
        for (const QString &line : lines) {
            p.drawText(QRect(0, y, width(), fm.height()), Qt::AlignHCenter | Qt::AlignTop, line);
            y += fm.height() - 1;
        }
        if (hasArrow())
            paintArrow(p, QPointF(width() / 2.0, y + 4), textColor);
        break;
    }
    case Kind::Small: {
        const QPixmap pm = icon().pixmap(iconSize(), devicePixelRatioF(), mode, state);
        const int iconY = (height() - iconSize().height()) / 2;
        p.drawPixmap(QPoint(3, iconY), pm);
        int x = 3 + iconSize().width() + 4;
        if (!m_label.isEmpty()) {
            p.drawText(QRect(x, 0, width() - x, height()), Qt::AlignLeft | Qt::AlignVCenter, m_label);
            x += fm.horizontalAdvance(m_label) + 4;
        }
        if (hasArrow())
            paintArrow(p, QPointF(x + 3, height() / 2.0 + 0.5), textColor);
        break;
    }
    case Kind::IconOnly: {
        if (icon().isNull() && hasArrow()) {
            // Customize-style glyph: a short bar above a down arrow.
            const QPointF c(width() / 2.0, height() / 2.0);
            p.fillRect(QRectF(c.x() - 3, c.y() - 3.5, 6, 1), textColor);
            paintArrow(p, QPointF(c.x(), c.y() + 1), textColor);
            break;
        }
        const QPixmap pm = icon().pixmap(iconSize(), devicePixelRatioF(), mode, state);
        const QSize logical = pm.deviceIndependentSize().toSize();
        p.drawPixmap(QPoint((width() - logical.width()) / 2, (height() - logical.height()) / 2), pm);
        break;
    }
    }
}

// ---------------------------------------------------------------------------
// RibbonGroup

RibbonGroup::RibbonGroup(const QString &caption, QWidget *parent)
    : QWidget(parent)
    , m_caption(caption)
{
    m_body = new QHBoxLayout(this);
    m_body->setContentsMargins(4, 2, 6, RibbonCaptionHeight + 1);
    m_body->setSpacing(2);
    setFixedHeight(2 + RibbonBodyHeight + RibbonCaptionHeight + 1);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void RibbonGroup::addWidget(QWidget *widget)
{
    m_body->addWidget(widget, 0, Qt::AlignTop);
}

void RibbonGroup::addLayout(QLayout *layout)
{
    m_body->addLayout(layout);
}

QSize RibbonGroup::minimumSizeHint() const
{
    QSize hint = QWidget::minimumSizeHint();
    hint.setWidth(std::max(hint.width(), fontMetrics().horizontalAdvance(m_caption) + 16));
    return hint;
}

void RibbonGroup::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const RibbonColors &c = colorsFor(this);
    p.setPen(c.caption);
    p.drawText(QRect(0, height() - RibbonCaptionHeight - 2, width() - 1, RibbonCaptionHeight),
               Qt::AlignCenter, m_caption);

    // Separator that fades at both ends, like the original.
    QLinearGradient g(QPointF(0, 3), QPointF(0, height() - 3));
    QColor clear = c.separator;
    clear.setAlpha(0);
    g.setColorAt(0, clear);
    g.setColorAt(0.15, c.separator);
    g.setColorAt(0.85, c.separator);
    g.setColorAt(1, clear);
    p.setPen(QPen(QBrush(g), 1));
    p.drawLine(QPointF(width() - 0.5, 3), QPointF(width() - 0.5, height() - 3));
}

// ---------------------------------------------------------------------------
// RibbonTab

RibbonTab::RibbonTab(const QString &title, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(2, 1, 2, 0);
    m_layout->setSpacing(0);
    m_layout->addStretch(1);
}

RibbonGroup *RibbonTab::addGroup(const QString &caption)
{
    auto *group = new RibbonGroup(caption, this);
    m_layout->insertWidget(m_layout->count() - 1, group);
    return group;
}

// ---------------------------------------------------------------------------
// Ribbon

Ribbon::Ribbon(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("ribbon"));
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 1);
    m_layout->setSpacing(0);

    m_tabRow = new QWidget(this);
    m_tabRowLayout = new QHBoxLayout(m_tabRow);
    m_tabRowLayout->setContentsMargins(4, 2, 4, 0);
    m_tabRowLayout->setSpacing(2);

    m_tabBar = new QTabBar(m_tabRow);
    m_tabBar->setObjectName(QStringLiteral("ribbonTabBar"));
    m_tabBar->setDrawBase(false);
    m_tabBar->setExpanding(false);
    // Ribbon tabs never scroll: the bar always takes its full size hint, and
    // that hint is refreshed whenever a tab is shown or hidden.
    m_tabBar->setUsesScrollButtons(false);
    m_tabBar->setElideMode(Qt::ElideNone);
    m_tabBar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_tabBar->setFocusPolicy(Qt::NoFocus);
    m_tabRowLayout->addWidget(m_tabBar, 0, Qt::AlignBottom);
    m_tabRowLayout->addStretch(1);

    m_minimizeButton = new QToolButton(m_tabRow);
    m_minimizeButton->setAutoRaise(true);
    m_minimizeButton->setIcon(chevronIcon(true));
    m_minimizeButton->setToolTip(QStringLiteral("Minimize the Ribbon"));
    m_minimizeButton->setFocusPolicy(Qt::NoFocus);
    m_tabRowLayout->addWidget(m_minimizeButton, 0, Qt::AlignVCenter);
    connect(m_minimizeButton, &QToolButton::clicked, this, [this] { setMinimized(!m_minimized); });

    m_helpButton = new QToolButton(m_tabRow);
    m_helpButton->setAutoRaise(true);
    m_helpButton->setIcon(helpIcon());
    m_helpButton->setIconSize(QSize(16, 16));
    m_helpButton->setToolTip(QStringLiteral("Help"));
    m_helpButton->setFocusPolicy(Qt::NoFocus);
    m_tabRowLayout->addWidget(m_helpButton, 0, Qt::AlignVCenter);

    m_layout->addWidget(m_tabRow);

    m_stack = new QStackedWidget(this);
    m_stack->setFixedHeight(2 + RibbonBodyHeight + RibbonCaptionHeight + 3);
    m_layout->addWidget(m_stack);

    connect(m_tabBar, &QTabBar::currentChanged, this, [this](int index) {
        if (index >= 0 && index < m_tabs.size())
            m_stack->setCurrentWidget(m_tabs[index]);
        if (m_minimized)
            setMinimized(false);
        update();
    });
}

void Ribbon::setQuickAccess(QWidget *widget)
{
    if (!widget)
        return;
    // The title bar (app icon, quick access toolbar, caption buttons) sits
    // above the tab row, as in the original.
    widget->setParent(this);
    m_layout->insertWidget(0, widget);
}

void Ribbon::setHelpAction(QAction *action)
{
    if (action)
        connect(m_helpButton, &QToolButton::clicked, action, &QAction::trigger);
}

RibbonTab *Ribbon::addTab(const QString &title)
{
    auto *tab = new RibbonTab(title, m_stack);
    addTabWidget(tab);
    return tab;
}

void Ribbon::addTabWidget(RibbonTab *tab)
{
    if (!tab)
        return;
    tab->setParent(m_stack);
    m_tabs.append(tab);
    m_stack->addWidget(tab);
    m_tabBar->addTab(tab->title());
}

void Ribbon::setFileMenu(QMenu *menu)
{
    if (!menu)
        return;
    auto *button = new FileButton(m_tabRow);
    button->setMenu(menu);
    m_tabRowLayout->insertWidget(0, button, 0, Qt::AlignBottom);
}

int Ribbon::indexOf(RibbonTab *tab) const
{
    return m_tabs.indexOf(tab);
}

void Ribbon::setCurrentTab(int index)
{
    m_tabBar->setCurrentIndex(index);
}

void Ribbon::setCurrentTabWidget(RibbonTab *tab)
{
    const int index = indexOf(tab);
    if (index >= 0)
        m_tabBar->setCurrentIndex(index);
}

void Ribbon::setTabVisible(RibbonTab *tab, bool visible)
{
    const int index = indexOf(tab);
    if (index < 0)
        return;
    m_tabBar->setTabVisible(index, visible);
    m_tabBar->updateGeometry();
    m_tabRowLayout->invalidate();
    if (!visible && m_tabBar->currentIndex() == index)
        m_tabBar->setCurrentIndex(0);
}

int Ribbon::currentTab() const
{
    return m_tabBar->currentIndex();
}

void Ribbon::showTextTab(bool show)
{
    if (!m_textTab && show)
        m_textTab = addTab(QStringLiteral("Text"));
    if (m_textTab)
        setTabVisible(m_textTab, show);
}

void Ribbon::setMinimized(bool minimized)
{
    m_minimized = minimized;
    m_stack->setVisible(!minimized);
    m_minimizeButton->setIcon(chevronIcon(!minimized));
    m_minimizeButton->setToolTip(minimized ? QStringLiteral("Expand the Ribbon")
                                           : QStringLiteral("Minimize the Ribbon"));
    update();
}

void Ribbon::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const RibbonColors &c = colorsFor(this);
    p.fillRect(rect(), c.rowBackground);

    const QRect body = m_stack->isVisible() ? m_stack->geometry() : QRect();
    if (!body.isEmpty()) {
        QLinearGradient g(body.topLeft(), body.bottomLeft());
        g.setColorAt(0, c.bodyTop);
        g.setColorAt(1, c.bodyBottom);
        p.fillRect(body, g);
    }

    // Top border of the body, open under the selected tab so the tab joins
    // the body, and a bottom border separating the ribbon from the canvas.
    const int top = m_tabRow->geometry().bottom() + 1;
    const int current = m_tabBar->currentIndex();
    QRect tabRect;
    if (current >= 0) {
        tabRect = m_tabBar->tabRect(current);
        tabRect.moveTopLeft(m_tabBar->mapTo(this, tabRect.topLeft()));
    }
    p.setPen(c.bodyBorder);
    if (tabRect.isValid() && !m_minimized) {
        p.drawLine(0, top, tabRect.left(), top);
        p.drawLine(tabRect.right(), top, width(), top);
    } else {
        p.drawLine(0, top, width(), top);
    }
    p.drawLine(0, height() - 1, width(), height() - 1);
}

// ---------------------------------------------------------------------------
// Factories

RibbonButton *bigButton(const QString &text, QWidget *parent)
{
    return new RibbonButton(RibbonButton::Kind::Large, text, parent);
}

RibbonButton *smallButton(const QString &text, QWidget *parent)
{
    return new RibbonButton(RibbonButton::Kind::Small, text, parent);
}

RibbonButton *iconButton(const QString &toolTip, QWidget *parent)
{
    auto *button = new RibbonButton(RibbonButton::Kind::IconOnly, QString(), parent);
    button->setToolTip(toolTip);
    return button;
}

RibbonButton *menuButton(const QString &text, QMenu *menu, QWidget *parent)
{
    auto *button = smallButton(text, parent);
    button->setDropDownMenu(menu);
    return button;
}

GalleryPopup::GalleryPopup(QWidget *parent)
    : QMenu(parent)
{
}

} // namespace lp
