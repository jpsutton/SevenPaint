// Printing, page setup and print preview.
#pragma once

class QWidget;

namespace lp {

class Editor;

void printImage(Editor *editor, QWidget *parent, bool preview);
void pageSetup(Editor *editor, QWidget *parent);

} // namespace lp
