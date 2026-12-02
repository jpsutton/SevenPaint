#include "prompts.h"

#include "core/editor.h"

#include <QMessageBox>

namespace lp {

bool confirmDiscard(Editor *editor, QWidget *parent)
{
    if (!editor->document.dirty)
        return true;
    const auto answer = QMessageBox::question(
        parent, QStringLiteral("Paint"),
        QStringLiteral("Do you want to save changes to %1?").arg(editor->title()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (answer == QMessageBox::Cancel)
        return false;
    if (answer == QMessageBox::Save) {
        // Saving goes through MainWindow; this prompt only handles discard.
        return false;
    }
    return true;
}

void showError(QWidget *parent, const QString &message)
{
    QMessageBox::warning(parent, QStringLiteral("Paint"), message);
}

} // namespace lp
