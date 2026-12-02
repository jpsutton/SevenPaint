#include "actions.h"

#include <QAction>

namespace lp {

Actions::Actions(QObject *parent)
    : QObject(parent)
{
}

Actions::~Actions()
{
    qDeleteAll(m_actions);
}

QAction *Actions::get(ActionId id) const
{
    return m_actions.value(int(id), nullptr);
}

QAction *Actions::create(ActionId id, const QString &text, const QKeySequence &shortcut)
{
    if (QAction *existing = get(id))
        return existing;
    auto *action = new QAction(text, this);
    if (!shortcut.isEmpty())
        action->setShortcut(shortcut);
    m_actions.insert(int(id), action);
    return action;
}

void Actions::add(ActionId id, QAction *action)
{
    if (!action)
        return;
    if (QAction *old = m_actions.take(int(id))) {
        if (old->parent() == this)
            delete old;
    }
    m_actions.insert(int(id), action);
}

QList<ActionId> Actions::ids() const
{
    QList<ActionId> out;
    out.reserve(m_actions.size());
    for (auto it = m_actions.cbegin(); it != m_actions.cend(); ++it)
        out.append(ActionId(it.key()));
    return out;
}

} // namespace lp
