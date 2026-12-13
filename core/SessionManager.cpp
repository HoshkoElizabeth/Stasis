#include "SessionManager.h"

#include <QSet>

SessionManager::SessionManager(INetworkBlocker &network, IProcessController &processes)
    : m_network(network)
    , m_processes(processes)
{
}

bool SessionManager::activate(const Profile &profile, const QDateTime &startedAt,
                              const QList<qint64> &alreadyFrozen)
{
    if (isActive())
        deactivate();

    m_lastError.clear();

    if (!m_network.block(profile.blockedDomains)) {
        m_lastError = m_network.lastError();
        return false;
    }

    m_active = profile;
    m_startedAt = startedAt;
    m_suspended = alreadyFrozen;
    m_owner.clear();
    freezeProfileProcesses();
    return true;
}

void SessionManager::deactivate()
{
    releaseProcesses(m_suspended);
    m_suspended.clear();
    m_owner.clear();

    if (!m_network.unblockAll())
        m_lastError = m_network.lastError();

    m_active.reset();
    m_startedAt = QDateTime();
}

SessionManager::EnforceResult SessionManager::enforce()
{
    EnforceResult result;
    if (!isActive())
        return result;

    if (!m_network.isBlocked(m_active->blockedDomains) && m_network.block(m_active->blockedDomains))
        result.hostsRepaired = true;

    result.newlyFrozen = freezeProfileProcesses();
    return result;
}

void SessionManager::releaseProcesses(const QList<qint64> &pids)
{
    for (qint64 pid : pids)
        m_processes.resume(pid);
}

int SessionManager::freezeProfileProcesses()
{
    int count = 0;
    for (const QString &name : std::as_const(m_active->frozenProcesses)) {
        const QList<qint64> pids = m_processes.findProcesses(name);
        for (qint64 pid : pids) {
            if (!m_suspended.contains(pid) && m_processes.suspend(pid)) {
                m_suspended << pid;
                ++count;
            }
            // заморожені до перезапуску служби теж отримують власника тут
            if (m_suspended.contains(pid) && !m_owner.contains(pid))
                m_owner.insert(pid, name);
        }
    }
    return count;
}

int SessionManager::pausedAppCount() const
{
    QSet<QString> apps;
    for (const QString &name : m_owner)
        apps.insert(name);
    return apps.size();
}
