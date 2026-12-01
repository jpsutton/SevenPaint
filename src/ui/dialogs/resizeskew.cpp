#include "resizeskew.h"

#include "core/editor.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <cmath>

namespace lp {

ResizeSkewDialog::ResizeSkewDialog(Editor *editor, QWidget *parent)
    : QDialog(parent)
    , m_editor(editor)
{
    setWindowTitle(QStringLiteral("Resize and Skew"));

    auto *layout = new QVBoxLayout(this);

    auto *resizeBox = new QGroupBox(QStringLiteral("Resize"), this);
    auto *resizeLayout = new QVBoxLayout(resizeBox);
    auto *unitRow = new QHBoxLayout;
    m_percentage = new QRadioButton(QStringLiteral("Percentage"), resizeBox);
    m_pixels = new QRadioButton(QStringLiteral("Pixels"), resizeBox);
    m_percentage->setChecked(true);
    unitRow->addWidget(m_percentage);
    unitRow->addWidget(m_pixels);
    unitRow->addStretch(1);
    resizeLayout->addLayout(unitRow);

    auto *form = new QFormLayout;
    m_width = new QSpinBox(resizeBox);
    m_height = new QSpinBox(resizeBox);
    m_width->setRange(1, 500);
    m_height->setRange(1, 500);
    m_width->setValue(100);
    m_height->setValue(100);
    m_width->setSuffix(QStringLiteral(" %"));
    m_height->setSuffix(QStringLiteral(" %"));
    m_aspect = new QCheckBox(QStringLiteral("Maintain aspect ratio"), resizeBox);
    form->addRow(QStringLiteral("Horizontal:"), m_width);
    form->addRow(QStringLiteral("Vertical:"), m_height);
    form->addRow(QString(), m_aspect);
    resizeLayout->addLayout(form);
    layout->addWidget(resizeBox);

    auto *skewBox = new QGroupBox(QStringLiteral("Skew"), this);
    auto *skewForm = new QFormLayout(skewBox);
    m_skewX = new QDoubleSpinBox(skewBox);
    m_skewY = new QDoubleSpinBox(skewBox);
    for (QDoubleSpinBox *spin : { m_skewX, m_skewY }) {
        spin->setRange(-89.0, 89.0);
        spin->setDecimals(0);
        spin->setSuffix(QStringLiteral(" °"));
    }
    skewForm->addRow(QStringLiteral("Horizontal:"), m_skewX);
    skewForm->addRow(QStringLiteral("Vertical:"), m_skewY);
    layout->addWidget(skewBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        apply();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    connect(m_percentage, &QRadioButton::toggled, this, &ResizeSkewDialog::unitsChanged);
    connect(m_width, &QSpinBox::valueChanged, this, &ResizeSkewDialog::widthChanged);
    connect(m_height, &QSpinBox::valueChanged, this, &ResizeSkewDialog::heightChanged);
}

void ResizeSkewDialog::unitsChanged()
{
    if (m_updating)
        return;
    m_updating = true;
    if (m_percentage->isChecked()) {
        m_width->setRange(1, 500);
        m_height->setRange(1, 500);
        m_width->setSuffix(QStringLiteral(" %"));
        m_height->setSuffix(QStringLiteral(" %"));
        m_width->setValue(100);
        m_height->setValue(100);
    } else {
        m_width->setRange(1, MaxImageDim);
        m_height->setRange(1, MaxImageDim);
        m_width->setSuffix(QString());
        m_height->setSuffix(QString());
        m_width->setValue(m_editor->document.width());
        m_height->setValue(m_editor->document.height());
    }
    m_updating = false;
}

void ResizeSkewDialog::widthChanged()
{
    if (m_updating || !m_aspect->isChecked())
        return;
    m_updating = true;
    if (m_percentage->isChecked())
        m_height->setValue(m_width->value());
    else if (m_editor->document.width() > 0)
        m_height->setValue(int(std::lround(double(m_width->value())
                                          * m_editor->document.height()
                                          / m_editor->document.width())));
    m_updating = false;
}

void ResizeSkewDialog::heightChanged()
{
    if (m_updating || !m_aspect->isChecked())
        return;
    m_updating = true;
    if (m_percentage->isChecked())
        m_width->setValue(m_height->value());
    else if (m_editor->document.height() > 0)
        m_width->setValue(int(std::lround(double(m_height->value())
                                         * m_editor->document.width()
                                         / m_editor->document.height())));
    m_updating = false;
}

void ResizeSkewDialog::apply()
{
    double sx = 100.0;
    double sy = 100.0;
    if (m_percentage->isChecked()) {
        sx = m_width->value();
        sy = m_height->value();
    } else if (m_editor->document.width() > 0 && m_editor->document.height() > 0) {
        sx = m_width->value() * 100.0 / m_editor->document.width();
        sy = m_height->value() * 100.0 / m_editor->document.height();
    }
    const double skewX = m_skewX->value();
    const double skewY = m_skewY->value();
    if (qFuzzyCompare(sx, 100.0) && qFuzzyCompare(sy, 100.0)
        && qFuzzyIsNull(skewX) && qFuzzyIsNull(skewY))
        return;
    const int newW = int(std::lround(m_editor->document.width() * sx / 100.0));
    const int newH = int(std::lround(m_editor->document.height() * sy / 100.0));
    if (newW > MaxImageDim || newH > MaxImageDim) {
        QMessageBox::warning(this, QStringLiteral("Resize"),
                             QStringLiteral("The resulting picture is too large."));
        return;
    }
    m_editor->resizeSkew(sx, sy, skewX, skewY);
}

} // namespace lp
