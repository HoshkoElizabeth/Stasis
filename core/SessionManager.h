#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include <QDateTime>
#include <QList>
#include <optional>

#include "model/Profile.h"
#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

class SessionManager
{
public:
    SessionManager(INetworkBlocker &network, IProcessController &processes);

    bool activate(const Profile &profile);

    void deactivate();

    bool isActive() const { return m_active.has_value(); }
    std::optional<Profile> activeProfile() const { return m_active; }
    QDateTime startedAt() const { return m_startedAt; }

    int suspendedCount() const { return m_suspended.size(); }

    QString lastError() const { return m_lastError; }

private:
    INetworkBlocker &m_network;
    IProcessController &m_processes;

    std::optional<Profile> m_active;
    QDateTime m_startedAt;
    QList<qint64> m_suspended;  // щоб розморозити рівно один раз
    QString m_lastError;
};

#endif // SESSIONMANAGER_H
