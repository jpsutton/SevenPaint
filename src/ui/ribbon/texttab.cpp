#include "texttab.h"

#include "core/editor.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFontDatabase>
#include <QToolButton>

namespace lp {

TextTab::TextTab(Editor *editor, QWidget *parent)
    : RibbonTab(QStringLiteral("Text"), parent)
    , m_editor(editor)
{
    RibbonGroup *fontGroup = addGroup(QStringLiteral("Font"));
    m_font = new QComboBox(fontGroup);
    m_font->addItems(QFontDatabase::families());
    m_font->setMinimumWidth(140);
    fontGroup->addWidget(m_font);
    m_size = new QComboBox(fontGroup);
    for (int size = 8; size <= 72; ++size)
        m_size->addItem(QString::number(size), size);
    fontGroup->addWidget(m_size);

    m_bold = toggle(QStringLiteral("B"), QStringLiteral("Bold"), fontGroup);
    m_italic = toggle(QStringLiteral("I"), QStringLiteral("Italic"), fontGroup);
    m_underline = toggle(QStringLiteral("U"), QStringLiteral("Underline"), fontGroup);
    m_strike = toggle(QStringLiteral("S"), QStringLiteral("Strike-through"), fontGroup);

    RibbonGroup *background = addGroup(QStringLiteral("Background"));
    m_opaque = toggle(QStringLiteral("Opaque"), QStringLiteral("Opaque background"), background);
    m_transparent = toggle(QStringLiteral("Transparent"), QStringLiteral("Transparent background"), background);
    auto *backgroundGroup = new QButtonGroup(this);
    backgroundGroup->setExclusive(true);
    backgroundGroup->addButton(m_opaque);
    backgroundGroup->addButton(m_transparent);

    connect(m_font, &QComboBox::currentTextChanged, this, [this](const QString &family) {
        m_editor->state.fontFamily = family;
        m_editor->requestRedraw();
    });
    connect(m_size, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_editor->state.fontSize = m_size->itemData(index).toInt();
        m_editor->requestRedraw();
    });
    connect(m_bold, &QToolButton::toggled, this, [this](bool on) { m_editor->state.bold = on; m_editor->requestRedraw(); });
    connect(m_italic, &QToolButton::toggled, this, [this](bool on) { m_editor->state.italic = on; m_editor->requestRedraw(); });
    connect(m_underline, &QToolButton::toggled, this, [this](bool on) { m_editor->state.underline = on; m_editor->requestRedraw(); });
    connect(m_strike, &QToolButton::toggled, this, [this](bool on) { m_editor->state.strike = on; m_editor->requestRedraw(); });
    connect(m_opaque, &QToolButton::toggled, this, [this](bool on) {
        if (on)
            m_editor->state.textOpaque = true;
        m_editor->requestRedraw();
    });
    connect(m_transparent, &QToolButton::toggled, this, [this](bool on) {
        if (on)
            m_editor->state.textOpaque = false;
        m_editor->requestRedraw();
    });

    connect(m_editor, &Editor::uiStateChanged, this, &TextTab::sync);
    sync();
}

QToolButton *TextTab::toggle(const QString &text, const QString &tip, RibbonGroup *group)
{
    auto *button = new QToolButton(group);
    button->setText(text);
    button->setToolTip(tip);
    button->setCheckable(true);
    button->setAutoRaise(true);
    group->addWidget(button);
    return button;
}

void TextTab::sync()
{
    const ToolState &state = m_editor->state;
    m_font->setCurrentText(state.fontFamily);
    const int index = m_size->findData(state.fontSize);
    if (index >= 0)
        m_size->setCurrentIndex(index);
    m_bold->setChecked(state.bold);
    m_italic->setChecked(state.italic);
    m_underline->setChecked(state.underline);
    m_strike->setChecked(state.strike);
    m_opaque->setChecked(state.textOpaque);
    m_transparent->setChecked(!state.textOpaque);
}

} // namespace lp
