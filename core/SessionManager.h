#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include <QDateTime>
#include <QHash>
#include <QList>
#include <optional>

#include "model/Profile.h"
#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

class SessionManager
{
public:
    SessionManager(INetworkBlocker &network, IProcessController &processes);

    // alreadyFrozen — PID, заморожені до перезапуску служби (строгий режим)
    bool activate(const Profile &profile, const QDateTime &startedAt = QDateTime::currentDateTime(),
                  const QList<qint64> &alreadyFrozen = {});
    void deactivate();

    // сторож: заморозити нові процеси й повернути блокування, якщо його прибрали
    struct EnforceResult
    {
        int newlyFrozen = 0;
        bool hostsRepaired = false;
        bool changed() const { return newlyFrozen > 0 || hostsRepaired; }
    };
    EnforceResult enforce();

    // розморозити процеси сесії, що лишилась після збою
    void releaseProcesses(const QList<qint64> &pids);

    bool isActive() const { return m_active.has_value(); }
    std::optional<Profile> activeProfile() const { return m_active; }
    QDateTime startedAt() const { return m_startedAt; }

    int suspendedCount() const { return m_suspended.size(); }
    // скільки записів простору мають хоч один заморожений процес:
    // Chrome із 16 процесами — це одна програма
    int pausedAppCount() const;
    QList<qint64> suspendedPids() const { return m_suspended; }

    QString lastError() const { return m_lastError; }

private:
    int freezeProfileProcesses();

    INetworkBlocker &m_network;
    IProcessController &m_processes;

    std::optional<Profile> m_active;
    QDateTime m_startedAt;
    QList<qint64> m_suspended;  // щоб розморозити рівно один раз
    QHash<qint64, QString> m_owner;  // PID -> запис простору, за яким його знайшли
    QString m_lastError;
};

#endif // SESSIONMANAGER_H
