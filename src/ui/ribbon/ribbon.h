// Ribbon primitives modelled on the Windows 7 "Scenic" ribbon used by Paint:
// a quick access row, a tab row with the blue File tab, and tabs made of
// captioned groups holding large, small and icon-only buttons.
#pragma once

#include <QMenu>
#include <QToolButton>
#include <QWidget>

class QHBoxLayout;
class QStackedWidget;
class QTabBar;
class QVBoxLayout;

namespace lp {

// Fixed geometry of the ribbon body, taken from the original at 96 dpi.
inline constexpr int RibbonBodyHeight = 70;    // button area of a group
inline constexpr int RibbonCaptionHeight = 17; // group caption strip
inline constexpr int RibbonSmallHeight = 22;   // one row of small buttons

// A ribbon button painted like the original instead of by the widget style.
// The label is kept separately from QToolButton::text() so a default action
// never replaces it. A label may contain "\n" for the two-line large buttons.
class RibbonButton : public QToolButton {
    Q_OBJECT
public:
    enum class Kind { Large, Small, IconOnly };

    RibbonButton(Kind kind, const QString &label, QWidget *parent = nullptr);

    Kind kind() const { return m_kind; }
    QString label() const { return m_label; }
    void setLabel(const QString &label);

    // Split buttons run their action from the upper part and open `menu`
    // from the lower part (large) or the arrow (small), like Paste.
    void setSplitMenu(QMenu *menu);
    QMenu *splitMenu() const { return m_splitMenu; }
    // Drop-down buttons open their menu from anywhere on the button.
    void setDropDownMenu(QMenu *menu);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    bool hasArrow() const;
    bool inMenuPart(const QPoint &pos) const;
    QRect actionPartRect() const;
    void popupMenu(QMenu *menu);

    Kind m_kind;
    QString m_label;
    QMenu *m_splitMenu = nullptr;
    bool m_menuOpen = false;
    bool m_hoverMenuPart = false;
};

// One captioned group. Paints its caption and the separator on its right.
class RibbonGroup : public QWidget {
    Q_OBJECT
public:
    explicit RibbonGroup(const QString &caption, QWidget *parent = nullptr);
    void addWidget(QWidget *widget);
    void addLayout(QLayout *layout);
    QHBoxLayout *body() const { return m_body; }
    QString caption() const { return m_caption; }

    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QHBoxLayout *m_body = nullptr;
    QString m_caption;
};

class RibbonTab : public QWidget {
    Q_OBJECT
public:
    explicit RibbonTab(const QString &title, QWidget *parent = nullptr);
    RibbonGroup *addGroup(const QString &caption);
    QString title() const { return m_title; }

private:
    QString m_title;
    QHBoxLayout *m_layout = nullptr;
};

class Ribbon : public QWidget {
    Q_OBJECT
public:
    explicit Ribbon(QWidget *parent = nullptr);
    RibbonTab *addTab(const QString &title);
    void addTabWidget(RibbonTab *tab);
    void setFileMenu(QMenu *menu);
    void setQuickAccess(QWidget *widget);
    void setHelpAction(QAction *action);
    void setCurrentTab(int index);
    void setCurrentTabWidget(RibbonTab *tab);
    void setTabVisible(RibbonTab *tab, bool visible);
    int currentTab() const;
    void showTextTab(bool show);
    bool isMinimized() const { return m_minimized; }
    void setMinimized(bool minimized);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int indexOf(RibbonTab *tab) const;

    QVBoxLayout *m_layout = nullptr;
    QWidget *m_tabRow = nullptr;
    QHBoxLayout *m_tabRowLayout = nullptr;
    QTabBar *m_tabBar = nullptr;
    QStackedWidget *m_stack = nullptr;
    QList<RibbonTab *> m_tabs;
    RibbonTab *m_textTab = nullptr;
    QToolButton *m_helpButton = nullptr;
    QToolButton *m_minimizeButton = nullptr;
    bool m_minimized = false;
};

// Factory helpers kept for existing callers.
RibbonButton *bigButton(const QString &text, QWidget *parent = nullptr);
RibbonButton *smallButton(const QString &text, QWidget *parent = nullptr);
RibbonButton *iconButton(const QString &toolTip, QWidget *parent = nullptr);
RibbonButton *menuButton(const QString &text, QMenu *menu, QWidget *parent = nullptr);

class GalleryPopup : public QMenu {
    Q_OBJECT
public:
    explicit GalleryPopup(QWidget *parent = nullptr);
};

} // namespace lp
