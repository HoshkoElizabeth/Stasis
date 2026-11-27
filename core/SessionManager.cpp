#include "SessionManager.h"

SessionManager::SessionManager(INetworkBlocker &network, IProcessController &processes)
    : m_network(network)
    , m_processes(processes)
{
}

bool SessionManager::activate(const Profile &profile)
{
    if (isActive())
        deactivate();

    m_lastError.clear();

    if (!m_network.block(profile.blockedDomains)) {
        m_lastError = m_network.lastError();
        return false;
    }

    for (const QString &name : profile.frozenProcesses) {
        const QList<qint64> pids = m_processes.findProcesses(name);
        for (qint64 pid : pids) {
            // Не заморожуємо той самий процес двічі
            if (!m_suspended.contains(pid) && m_processes.suspend(pid))
                m_suspended << pid;
        }
    }

    m_active = profile;
    m_startedAt = QDateTime::currentDateTime();
    return true;
}

void SessionManager::deactivate()
{
    for (qint64 pid : std::as_const(m_suspended))
        m_processes.resume(pid);
    m_suspended.clear();

    if (!m_network.unblockAll())
        m_lastError = m_network.lastError();

    m_active.reset();
    m_startedAt = QDateTime();
}
