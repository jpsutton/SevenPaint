// Resize and skew dialog.
#pragma once

#include <QDialog>

class QCheckBox;
class QDoubleSpinBox;
class QRadioButton;
class QSpinBox;

namespace lp {

class Editor;

class ResizeSkewDialog : public QDialog {
    Q_OBJECT
public:
    explicit ResizeSkewDialog(Editor *editor, QWidget *parent = nullptr);

private:
    void unitsChanged();
    void widthChanged();
    void heightChanged();
    void apply();

    Editor *m_editor = nullptr;
    QRadioButton *m_percentage = nullptr;
    QRadioButton *m_pixels = nullptr;
    QSpinBox *m_width = nullptr;
    QSpinBox *m_height = nullptr;
    QCheckBox *m_aspect = nullptr;
    QDoubleSpinBox *m_skewX = nullptr;
    QDoubleSpinBox *m_skewY = nullptr;
    bool m_updating = false;
};

} // namespace lp
