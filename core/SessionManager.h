#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include <QDateTime>
#include <QList>
#include <optional>

#include "model/Profile.h"
#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

// Керує активною сесією: вмикає профіль, перемикає, вимикає.
// Працює ЛИШЕ через порти, тому однаковий для Windows і Linux.
class SessionManager
{
public:
    SessionManager(INetworkBlocker &network, IProcessController &processes);

    // Активувати профіль. Якщо інший уже активний — спершу знімаємо його правила.
    bool activate(const Profile &profile);

    // Завершити сесію і повернути систему в звичайний стан
    void deactivate();

    bool isActive() const { return m_active.has_value(); }
    std::optional<Profile> activeProfile() const { return m_active; }
    QDateTime startedAt() const { return m_startedAt; }

    // Скільки процесів зараз заморожено нами
    int suspendedCount() const { return m_suspended.size(); }

    QString lastError() const { return m_lastError; }

private:
    INetworkBlocker &m_network;
    IProcessController &m_processes;

    std::optional<Profile> m_active;
    QDateTime m_startedAt;
    QList<qint64> m_suspended;  // запам'ятовуємо, щоб розморозити рівно один раз
    QString m_lastError;
};

#endif // SESSIONMANAGER_H
