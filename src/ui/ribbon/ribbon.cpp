#include "ribbon.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace lp {

RibbonGroup::RibbonGroup(const QString &caption, QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(4, 2, 4, 2);
    outer->setSpacing(1);

    auto *row = new QWidget(this);
    m_body = new QHBoxLayout(row);
    m_body->setContentsMargins(0, 0, 0, 0);
    m_body->setSpacing(2);
    outer->addWidget(row, 1);

    if (!caption.isEmpty()) {
        auto *label = new QLabel(caption, this);
        label->setAlignment(Qt::AlignHCenter);
        label->setObjectName(QStringLiteral("ribbonGroupCaption"));
        outer->addWidget(label);
        m_caption = label;
    }
}

void RibbonGroup::addWidget(QWidget *widget)
{
    m_body->addWidget(widget);
}

void RibbonGroup::addLayout(QLayout *layout)
{
    m_body->addLayout(layout);
}

RibbonTab::RibbonTab(const QString &title, QWidget *parent)
    : QWidget(parent)
    , m_title(title)
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(2, 2, 2, 2);
    m_layout->setSpacing(2);
    m_layout->addStretch(1);
}

RibbonGroup *RibbonTab::addGroup(const QString &caption)
{
    auto *group = new RibbonGroup(caption, this);
    m_layout->insertWidget(m_layout->count() - 1, group);
    return group;
}

Ribbon::Ribbon(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("ribbon"));
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("ribbonTabs"));
    m_tabs->setDocumentMode(true);
    m_layout->addWidget(m_tabs);
}

void Ribbon::setQuickAccess(QWidget *widget)
{
    if (!widget)
        return;
    auto *row = new QWidget(this);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(4, 1, 4, 1);
    layout->setSpacing(2);
    layout->addWidget(widget);
    layout->addStretch(1);
    m_layout->insertWidget(0, row);
}

RibbonTab *Ribbon::addTab(const QString &title)
{
    auto *tab = new RibbonTab(title, m_tabs);
    m_tabs->addTab(tab, title);
    return tab;
}

void Ribbon::addTabWidget(RibbonTab *tab)
{
    if (tab)
        m_tabs->addTab(tab, tab->title());
}

void Ribbon::setFileMenu(QMenu *menu)
{
    if (!menu)
        return;
    auto *button = new QToolButton(m_tabs);
    button->setObjectName(QStringLiteral("fileButton"));
    button->setText(QStringLiteral("File"));
    button->setPopupMode(QToolButton::InstantPopup);
    button->setMenu(menu);
    m_tabs->setCornerWidget(button, Qt::TopLeftCorner);
}

void Ribbon::setCurrentTab(int index)
{
    m_tabs->setCurrentIndex(index);
}

int Ribbon::currentTab() const
{
    return m_tabs->currentIndex();
}

void Ribbon::setCurrentTabWidget(RibbonTab *tab)
{
    if (tab)
        m_tabs->setCurrentIndex(m_tabs->indexOf(tab));
}

void Ribbon::setTabVisible(RibbonTab *tab, bool visible)
{
    if (tab)
        m_tabs->setTabVisible(m_tabs->indexOf(tab), visible);
}

void Ribbon::showTextTab(bool show)
{
    if (!m_textTab && show) {
        m_textTab = addTab(QStringLiteral("Text"));
    }
    if (m_textTab)
        m_tabs->setTabVisible(m_tabs->indexOf(m_textTab), show);
}

QToolButton *bigButton(const QString &text, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setText(text);
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setAutoRaise(true);
    button->setIconSize(QSize(32, 32));
    button->setMinimumSize(46, 54);
    button->setMinimumWidth(qMax(46, button->fontMetrics().horizontalAdvance(text) + 12));
    button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    return button;
}

QToolButton *smallButton(const QString &text, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setText(text);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    button->setIconSize(QSize(16, 16));
    button->setMinimumHeight(20);
    button->setMinimumWidth(button->fontMetrics().horizontalAdvance(text) + 24);
    button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    return button;
}

QToolButton *menuButton(const QString &text, QMenu *menu, QWidget *parent)
{
    auto *button = smallButton(text, parent);
    button->setMenu(menu);
    button->setPopupMode(QToolButton::InstantPopup);
    return button;
}

GalleryPopup::GalleryPopup(QWidget *parent)
    : QMenu(parent)
{
}

} // namespace lp
