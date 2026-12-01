#include "print.h"

#include "core/editor.h"

#include <QPageSetupDialog>
#include <QPainter>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPrinter>

#include <algorithm>

namespace lp {

namespace {

QPageLayout &sessionLayout()
{
    static QPageLayout layout;
    return layout;
}

void renderPage(QPainter &painter, QPrinter &printer, const QImage &image,
                double dpiX, double dpiY)
{
    if (image.isNull())
        return;
    const QRectF page = printer.pageRect(QPrinter::DevicePixel);
    const double imageDpiX = dpiX > 0 ? dpiX : 96.0;
    const double imageDpiY = dpiY > 0 ? dpiY : 96.0;
    QSizeF target(image.width() * printer.resolution() / imageDpiX,
                  image.height() * printer.resolution() / imageDpiY);
    const double scale = std::min(1.0, std::min(page.width() / target.width(),
                                                page.height() / target.height()));
    target *= scale;
    const QRectF targetRect(page.x() + (page.width() - target.width()) / 2.0,
                            page.y(), target.width(), target.height());
    painter.setRenderHint(QPainter::SmoothPixmapTransform, scale < 1.0);
    painter.drawImage(targetRect, image);
}

void preparePrinter(QPrinter &printer)
{
    QPageLayout &layout = sessionLayout();
    if (layout.isValid())
        printer.setPageLayout(layout);
    else
        layout = printer.pageLayout();
}

} // namespace

void printImage(Editor *editor, QWidget *parent, bool preview)
{
    editor->toolCommitPending();
    QPrinter printer(QPrinter::HighResolution);
    preparePrinter(printer);

    if (preview) {
        QPrintPreviewDialog dialog(&printer, parent);
        QObject::connect(&dialog, &QPrintPreviewDialog::paintRequested, editor,
                         [editor, &printer](QPrinter *requested) {
            QPainter painter(requested);
            renderPage(painter, *requested, editor->document.image,
                       editor->document.dpiX, editor->document.dpiY);
        });
        dialog.exec();
    } else {
        QPrintDialog dialog(&printer, parent);
        if (dialog.exec() != QDialog::Accepted)
            return;
        QPainter painter(&printer);
        renderPage(painter, printer, editor->document.image,
                   editor->document.dpiX, editor->document.dpiY);
    }
    sessionLayout() = printer.pageLayout();
}

void pageSetup(Editor *, QWidget *parent)
{
    QPrinter printer(QPrinter::HighResolution);
    preparePrinter(printer);
    QPageSetupDialog dialog(&printer, parent);
    if (dialog.exec() == QDialog::Accepted)
        sessionLayout() = printer.pageLayout();
}

} // namespace lp
