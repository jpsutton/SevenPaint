#include "about.h"

#include "core/appinfo.h"

#include <QMessageBox>

namespace lp {

void showAbout(QWidget *parent)
{
    QMessageBox::about(parent, QStringLiteral("About Paint"),
        QStringLiteral("<b>Paint %1</b><br>"
                       "A Qt 6 port of the Windows 7 Paint re-implementation for Linux.<br><br>"
                       "Original behaviour recovered from mspaint.exe 6.1.7600.")
            .arg(QString::fromLatin1(AppVersion)));
}

} // namespace lp
