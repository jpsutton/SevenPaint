#include "properties.h"

#include "core/editor.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSpinBox>
#include <QVBoxLayout>

#include <cmath>

namespace lp {

PropertiesDialog::PropertiesDialog(Editor *editor, QWidget *parent)
    : QDialog(parent)
    , m_editor(editor)
{
    setWindowTitle(QStringLiteral("Properties"));

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    layout->addLayout(form);

    auto *fileRow = new QWidget(this);
    auto *fileLayout = new QVBoxLayout(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    m_lastSaved = new QLabel(fileRow);
    m_diskSize = new QLabel(fileRow);
    m_resolution = new QLabel(fileRow);
    fileLayout->addWidget(m_lastSaved);
    fileLayout->addWidget(m_diskSize);
    fileLayout->addWidget(m_resolution);
    form->addRow(QStringLiteral("File:"), fileRow);

    m_units = new QComboBox(this);
    m_units->addItem(QStringLiteral("Pixels"), 0);
    m_units->addItem(QStringLiteral("Inches"), 1);
    m_units->addItem(QStringLiteral("Centimetres"), 2);
    form->addRow(QStringLiteral("Units:"), m_units);

    m_width = new QSpinBox(this);
    m_width->setRange(1, MaxImageDim);
    m_height = new QSpinBox(this);
    m_height->setRange(1, MaxImageDim);
    form->addRow(QStringLiteral("Width:"), m_width);
    form->addRow(QStringLiteral("Height:"), m_height);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    auto *defaultButton = buttons->addButton(QStringLiteral("Default"), QDialogButtonBox::ResetRole);
    auto *monoButton = buttons->addButton(QStringLiteral("Black and white"), QDialogButtonBox::ActionRole);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        apply();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(defaultButton, &QPushButton::clicked, this, &PropertiesDialog::setDefaultSize);
    connect(monoButton, &QPushButton::clicked, this, &PropertiesDialog::toMonochrome);
    connect(m_units, &QComboBox::currentIndexChanged, this, &PropertiesDialog::unitChanged);
    connect(m_width, &QSpinBox::valueChanged, this, [this](int value) {
        if (m_updating)
            return;
        const double dpi = m_editor->document.dpiX > 0 ? m_editor->document.dpiX : 96.0;
        const double f = m_unit == 1 ? dpi : m_unit == 2 ? dpi / 2.54 : 1.0;
        m_pixelWidth = qMax(1, int(std::lround(value * f)));
    });
    connect(m_height, &QSpinBox::valueChanged, this, [this](int value) {
        if (m_updating)
            return;
        const double dpi = m_editor->document.dpiY > 0 ? m_editor->document.dpiY : 96.0;
        const double f = m_unit == 1 ? dpi : m_unit == 2 ? dpi / 2.54 : 1.0;
        m_pixelHeight = qMax(1, int(std::lround(value * f)));
    });

    m_updating = true;
    m_pixelWidth = m_editor->document.width();
    m_pixelHeight = m_editor->document.height();
    m_width->setValue(m_pixelWidth);
    m_height->setValue(m_pixelHeight);
    m_updating = false;
    refreshInfo();
}

void PropertiesDialog::refreshInfo()
{
    const Document &doc = m_editor->document;
    if (doc.filename.isEmpty()) {
        m_lastSaved->setText(QStringLiteral("Last saved: never"));
        m_diskSize->setText(QStringLiteral("Size on disk: unknown"));
    } else {
        const QFileInfo info(doc.filename);
        m_lastSaved->setText(QStringLiteral("Last saved: %1")
                                 .arg(info.lastModified().toString(Qt::TextDate)));
        m_diskSize->setText(QStringLiteral("Size on disk: %1")
                                .arg(QLocale().formattedDataSize(info.size())));
    }
    m_resolution->setText(QStringLiteral("Resolution: %1 x %2 DPI")
                              .arg(doc.dpiX, 0, 'f', 0)
                              .arg(doc.dpiY, 0, 'f', 0));
}

void PropertiesDialog::unitChanged()
{
    if (m_updating)
        return;
    const int newUnit = m_units->currentData().toInt();
    const double dpi = m_editor->document.dpiX > 0 ? m_editor->document.dpiX : 96.0;
    auto factor = [dpi](int unit) {
        return unit == 1 ? dpi : unit == 2 ? dpi / 2.54 : 1.0;
    };

    // The pixel size is updated as the user edits the spin boxes, so unit
    // switches never round-trip through a rounded display value.
    m_unit = newUnit;

    const double f = factor(m_unit);
    m_updating = true;
    if (m_unit == 0) {
        m_width->setRange(1, MaxImageDim);
        m_height->setRange(1, MaxImageDim);
        m_width->setSuffix(QString());
        m_height->setSuffix(QString());
    } else {
        m_width->setRange(1, int(MaxImageDim / f));
        m_height->setRange(1, int(MaxImageDim / f));
        m_width->setSuffix(m_unit == 1 ? QStringLiteral(" in") : QStringLiteral(" cm"));
        m_height->setSuffix(m_unit == 1 ? QStringLiteral(" in") : QStringLiteral(" cm"));
    }
    m_width->setValue(int(std::lround(m_pixelWidth / f)));
    m_height->setValue(int(std::lround(m_pixelHeight / f)));
    m_updating = false;
}

void PropertiesDialog::apply()
{
    const int unit = m_units->currentData().toInt();
    const double dpi = m_editor->document.dpiX > 0 ? m_editor->document.dpiX : 96.0;
    double factor = 1.0;
    if (unit == 1)
        factor = dpi;
    else if (unit == 2)
        factor = dpi / 2.54;
    const int w = qBound(1, int(std::lround(m_width->value() * factor)), MaxImageDim);
    const int h = qBound(1, int(std::lround(m_height->value() * factor)), MaxImageDim);
    if (w != m_editor->document.width() || h != m_editor->document.height())
        m_editor->setSize(w, h);
}

void PropertiesDialog::toMonochrome()
{
    const auto answer = QMessageBox::warning(
        this, QStringLiteral("Black and white"),
        QStringLiteral("This converts the picture to black and white and cannot be undone. Continue?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        m_editor->toMonochrome();
        refreshInfo();
    }
}

void PropertiesDialog::setDefaultSize()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const QSize available = screen ? screen->availableGeometry().size() : QSize(1024, 768);
    m_units->setCurrentIndex(0);
    m_width->setValue(int(available.width() * 0.6));
    m_height->setValue(int(available.height() * 0.6));
}

} // namespace lp
