#include "clipboard.h"

#include <QClipboard>
#include <QImage>
#include <QMimeData>
#include <QUrl>

namespace lp {

QtClipboardPort::QtClipboardPort(QClipboard *clipboard)
    : m_clipboard(clipboard)
{
}

QtClipboardPort::~QtClipboardPort() = default;

void QtClipboardPort::setText(const QString &text)
{
    if (m_clipboard)
        m_clipboard->setText(text);
}

QString QtClipboardPort::text() const
{
    return m_clipboard ? m_clipboard->text() : QString();
}

void QtClipboardPort::setImage(const QImage &image)
{
    if (m_clipboard)
        m_clipboard->setImage(image);
}

QImage QtClipboardPort::image() const
{
    return m_clipboard ? m_clipboard->image() : QImage();
}

void QtClipboardPort::setUrls(const QList<QUrl> &urls)
{
    if (!m_clipboard)
        return;
    auto *data = new QMimeData;
    data->setUrls(urls);
    m_clipboard->setMimeData(data);
}

QList<QUrl> QtClipboardPort::urls() const
{
    if (!m_clipboard || !m_clipboard->mimeData())
        return {};
    return m_clipboard->mimeData()->urls();
}

} // namespace lp
