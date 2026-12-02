// Contextual Text tab.
#pragma once

#include "ribbon.h"

class QComboBox;
class QToolButton;

namespace lp {

class Editor;

class TextTab : public RibbonTab {
    Q_OBJECT
public:
    explicit TextTab(Editor *editor, QWidget *parent = nullptr);

private:
    void sync();
    QToolButton *toggle(const QString &text, const QString &tip, RibbonGroup *group);

    Editor *m_editor = nullptr;
    QComboBox *m_font = nullptr;
    QComboBox *m_size = nullptr;
    QToolButton *m_bold = nullptr;
    QToolButton *m_italic = nullptr;
    QToolButton *m_underline = nullptr;
    QToolButton *m_strike = nullptr;
    QToolButton *m_opaque = nullptr;
    QToolButton *m_transparent = nullptr;
};

} // namespace lp
