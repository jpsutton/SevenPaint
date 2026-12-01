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
    bool m_updating = false;
};

} // namespace lp
