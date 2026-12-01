// Ribbon primitives: tab, group, big/small/menu buttons, gallery popup.
#pragma once

#include <QMenu>
#include <QWidget>

class QHBoxLayout;
class QTabWidget;
class QToolButton;
class QVBoxLayout;

namespace lp {

class RibbonGroup : public QWidget {
    Q_OBJECT
public:
    explicit RibbonGroup(const QString &caption, QWidget *parent = nullptr);
    void addWidget(QWidget *widget);
    void addLayout(QLayout *layout);
    QHBoxLayout *body() const { return m_body; }

private:
    QHBoxLayout *m_body = nullptr;
    QWidget *m_caption = nullptr;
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
    void setCurrentTab(int index);
    void setCurrentTabWidget(RibbonTab *tab);
    void setTabVisible(RibbonTab *tab, bool visible);
    int currentTab() const;
    void showTextTab(bool show);

private:
    QVBoxLayout *m_layout = nullptr;
    QTabWidget *m_tabs = nullptr;
    RibbonTab *m_textTab = nullptr;
};

QToolButton *bigButton(const QString &text, QWidget *parent = nullptr);
QToolButton *smallButton(const QString &text, QWidget *parent = nullptr);
QToolButton *menuButton(const QString &text, QMenu *menu, QWidget *parent = nullptr);

class GalleryPopup : public QMenu {
    Q_OBJECT
public:
    explicit GalleryPopup(QWidget *parent = nullptr);
};

} // namespace lp
