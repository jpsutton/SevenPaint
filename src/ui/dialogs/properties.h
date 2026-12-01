// Image properties: size, units, resolution, file info, monochrome.
#pragma once

#include <QDialog>

class QComboBox;
class QLabel;
class QSpinBox;

namespace lp {

class Editor;

class PropertiesDialog : public QDialog {
    Q_OBJECT
public:
    explicit PropertiesDialog(Editor *editor, QWidget *parent = nullptr);

private:
    void refreshInfo();
    void unitChanged();
    void apply();
    void toMonochrome();
    void setDefaultSize();

    Editor *m_editor = nullptr;
    QComboBox *m_units = nullptr;
    QSpinBox *m_width = nullptr;
    QSpinBox *m_height = nullptr;
    QLabel *m_lastSaved = nullptr;
    QLabel *m_diskSize = nullptr;
    QLabel *m_resolution = nullptr;
    int m_unit = 0;          // 0 px, 1 in, 2 cm
    int m_pixelWidth = 1;
    int m_pixelHeight = 1;
    bool m_updating = false;
};

} // namespace lp
