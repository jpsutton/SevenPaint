// Recent pictures, replacing GtkRecentManager.
#pragma once

#include <QString>
#include <QStringList>

namespace lp {

class RecentFiles {
public:
    static constexpr int MaxEntries = 9;

    explicit RecentFiles(const QString &filePath = QString());

    QStringList entries() const { return m_entries; }
    void add(const QString &path);
    void load();
    void save() const;

private:
    QString m_filePath;
    QStringList m_entries;
};

} // namespace lp
