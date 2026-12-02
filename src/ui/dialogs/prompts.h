// Common prompts: unsaved changes, error boxes.
#pragma once

#include <QString>

class QWidget;

namespace lp {

class Editor;

bool confirmDiscard(Editor *editor, QWidget *parent);
void showError(QWidget *parent, const QString &message);

} // namespace lp
