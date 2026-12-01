#include "recent.h"

#include "settings.h"

#include <QFileInfo>
#include <QSettings>

namespace lp {

RecentFiles::RecentFiles(const QString &filePath)
    : m_filePath(filePath.isEmpty() ? Settings::filePath() : filePath)
{
    load();
}

void RecentFiles::load()
{
    QSettings s(m_filePath, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Recent"));
    m_entries.clear();
    for (int i = 0; i < MaxEntries; ++i) {
        const QString value = s.value(QStringLiteral("File%1").arg(i)).toString();
        if (!value.isEmpty() && !m_entries.contains(value))
            m_entries.append(value);
    }
    s.endGroup();
}

void RecentFiles::add(const QString &path)
{
    const QString absolute = QFileInfo(path).absoluteFilePath();
    m_entries.removeAll(absolute);
    m_entries.prepend(absolute);
    while (m_entries.size() > MaxEntries)
        m_entries.removeLast();
    save();
}

void RecentFiles::save() const
{
    QSettings s(m_filePath, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Recent"));
    s.remove(QString());
    for (int i = 0; i < m_entries.size(); ++i)
        s.setValue(QStringLiteral("File%1").arg(i), m_entries[i]);
    s.endGroup();
    s.sync();
}

} // namespace lp
