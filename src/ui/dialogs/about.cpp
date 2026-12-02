#include "about.h"

#include "core/appinfo.h"

#include <QMessageBox>

namespace lp {

void showAbout(QWidget *parent)
{
    QMessageBox::about(parent, QStringLiteral("About %1").arg(QString::fromLatin1(AppDisplayName)),
        QStringLiteral("<b>%1 %2</b><br>"
                       "Windows 7 Paint, re-implemented in Qt 6.<br><br>"
                       "Based on <a href=\"https://github.com/Thingybob8055/linux-paint\">linpaint</a> "
                       "by Akshay Gopinath, whose behaviour was recovered from mspaint.exe 6.1.7600.<br>"
                       "<a href=\"https://github.com/jpsutton/SevenPaint\">github.com/jpsutton/SevenPaint</a><br><br>"
                       "Not affiliated with or endorsed by Microsoft.")
            .arg(QString::fromLatin1(AppDisplayName), QString::fromLatin1(AppVersion)));
}

} // namespace lp
