// QClipboard implementation of the core ClipboardPort.
#pragma once

#include "core/clipboardport.h"

class QClipboard;

namespace lp {

class QtClipboardPort : public ClipboardPort {
public:
    explicit QtClipboardPort(QClipboard *clipboard);
    ~QtClipboardPort() override;

    void setText(const QString &text) override;
    QString text() const override;
    void setImage(const QImage &image) override;
    QImage image() const override;
    void setUrls(const QList<QUrl> &urls) override;
    QList<QUrl> urls() const override;

private:
    QClipboard *m_clipboard = nullptr;
};

} // namespace lp
