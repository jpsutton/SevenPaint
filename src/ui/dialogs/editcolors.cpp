#include "editcolors.h"

#include "core/editor.h"

#include <QColorDialog>

namespace lp {

void editColors(Editor *editor, QWidget *parent)
{
    const int which = editor->state.activeColor;
    const Rgb current = which == 2 ? editor->state.color2 : editor->state.color1;
    QColorDialog dialog(current.toQColor(), parent);
    dialog.setOption(QColorDialog::ShowAlphaChannel, false);
    dialog.setWindowTitle(QStringLiteral("Edit colours"));
    for (int i = 0; i < editor->state.customCount; ++i)
        dialog.setCustomColor(i, editor->state.custom[i].toQColor());
    if (dialog.exec() != QDialog::Accepted)
        return;
    const QColor color = dialog.currentColor();
    if (!color.isValid())
        return;
    editor->setColor(which, Rgb::fromQColor(color));
    editor->addCustomColor(Rgb::fromQColor(color));
}

} // namespace lp
