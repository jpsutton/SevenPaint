// Clipboard boundary. The UI injects a QClipboard implementation; tests
// inject a fake so the text tool can run headless.
#pragma once

#include <QImage>
#include <QList>
#include <QString>
#include <QUrl>

namespace lp {

class ClipboardPort {
public:
    virtual ~ClipboardPort() = default;

    virtual void setText(const QString &text) = 0;
    virtual QString text() const = 0;

    virtual void setImage(const QImage &image) = 0;
    virtual QImage image() const = 0;

    virtual void setUrls(const QList<QUrl> &urls) = 0;
    virtual QList<QUrl> urls() const = 0;
};

} // namespace lp
