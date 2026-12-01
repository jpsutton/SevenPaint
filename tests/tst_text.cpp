#include "core/clipboardport.h"
#include "core/editor.h"
#include "core/tools/toolmanager.h"

#include <QtTest>

#include <QImage>

using namespace lp;

class FakeClipboard : public ClipboardPort {
public:
    void setText(const QString &text) override { m_text = text; }
    QString text() const override { return m_text; }
    void setImage(const QImage &image) override { m_image = image; }
    QImage image() const override { return m_image; }
    void setUrls(const QList<QUrl> &urls) override { m_urls = urls; }
    QList<QUrl> urls() const override { return m_urls; }

private:
    QString m_text;
    QImage m_image;
    QList<QUrl> m_urls;
};

class TstText : public QObject {
    Q_OBJECT
private:
    static PointerEvent pointer(QPointF pos, Button button = Button::Left)
    {
        PointerEvent e;
        e.imagePos = pos;
        e.button = button;
        return e;
    }

    static KeyEvent key(Key k, const QString &text = QString(), Mods mods = Mods())
    {
        KeyEvent e;
        e.key = k;
        e.text = text;
        e.mods = mods;
        return e;
    }

    static void type(Editor &editor, const QString &text)
    {
        for (const QChar ch : text) {
            const Key k = ch.isLetter()
                ? Key(int(Key::A) + ch.toLower().unicode() - 'a')
                : ch == QLatin1Char('\n') ? Key::Return : Key::None;
            editor.toolKey(key(k, QString(ch)));
        }
    }

    static void openBox(Editor &editor)
    {
        editor.tools().select(ToolId::Text);
        editor.toolPress(pointer(QPointF(10, 10)));
        editor.toolMotion(pointer(QPointF(190, 70)));
        editor.toolRelease(pointer(QPointF(190, 70)));
    }

private slots:
    void insertSelectCopy()
    {
        Editor editor;
        editor.setImage(QImage(200, 100, QImage::Format_ARGB32_Premultiplied));
        editor.document.image.fill(Qt::white);
        FakeClipboard clipboard;
        editor.setClipboard(&clipboard);
        openBox(editor);

        type(editor, QStringLiteral("hello"));
        editor.toolKey(key(Key::A, QString(), Mod::Control));
        editor.toolKey(key(Key::C, QString(), Mod::Control));
        QCOMPARE(clipboard.text(), QStringLiteral("hello"));
    }

    void navigationAndDeletion()
    {
        Editor editor;
        editor.setImage(QImage(200, 100, QImage::Format_ARGB32_Premultiplied));
        editor.document.image.fill(Qt::white);
        FakeClipboard clipboard;
        editor.setClipboard(&clipboard);
        openBox(editor);

        type(editor, QStringLiteral("abc"));
        editor.toolKey(key(Key::Home));
        editor.toolKey(key(Key::Right, QString(), Mod::Shift));
        editor.toolKey(key(Key::C, QString(), Mod::Control));
        QCOMPARE(clipboard.text(), QStringLiteral("a"));

        editor.toolKey(key(Key::Delete));
        editor.toolKey(key(Key::A, QString(), Mod::Control));
        editor.toolKey(key(Key::C, QString(), Mod::Control));
        QCOMPARE(clipboard.text(), QStringLiteral("bc"));

        editor.toolKey(key(Key::End));
        editor.toolKey(key(Key::Backspace));
        editor.toolKey(key(Key::A, QString(), Mod::Control));
        editor.toolKey(key(Key::C, QString(), Mod::Control));
        QCOMPARE(clipboard.text(), QStringLiteral("b"));
    }

    void commitIsUndoable()
    {
        Editor editor;
        editor.setImage(QImage(200, 100, QImage::Format_ARGB32_Premultiplied));
        editor.document.image.fill(Qt::white);
        openBox(editor);
        type(editor, QStringLiteral("X"));
        editor.toolKey(key(Key::Escape));
        QVERIFY(editor.undoStack.undoCount() > 0);

        const QImage after = editor.document.image;
        editor.undo();
        QVERIFY(editor.document.image != after);
    }

    void imeCommit()
    {
        Editor editor;
        editor.setImage(QImage(200, 100, QImage::Format_ARGB32_Premultiplied));
        editor.document.image.fill(Qt::white);
        FakeClipboard clipboard;
        editor.setClipboard(&clipboard);
        openBox(editor);
        editor.toolInputMethod(QStringLiteral("日本"), QStringLiteral("にほ"));
        editor.toolInputMethod(QString(), QString());
        editor.toolKey(key(Key::A, QString(), Mod::Control));
        editor.toolKey(key(Key::C, QString(), Mod::Control));
        QCOMPARE(clipboard.text(), QStringLiteral("日本"));
    }
};

QTEST_MAIN(TstText)
#include "tst_text.moc"
