#ifndef FAKEPORTS_H
#define FAKEPORTS_H

#include <QHash>
#include <QSet>

#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

// "Заглушки" портів: імітують ОС у пам'яті, нічого реально не блокують.
// Завдяки цьому ядро можна тестувати без прав адміністратора.

class FakeNetworkBlocker : public INetworkBlocker
{
public:
    bool block(const QStringList &domains) override
    {
        if (failNext) {
            failNext = false;
            return false;
        }
        blocked = domains;
        return true;
    }
    bool unblockAll() override
    {
        blocked.clear();
        return true;
    }
    QString lastError() const override { return "fake error"; }

    QStringList blocked;
    bool failNext = false;
};

class FakeProcessController : public IProcessController
{
public:
    QList<qint64> findProcesses(const QString &name) override { return running.value(name); }
    bool suspend(qint64 pid) override
    {
        suspendCalls[pid]++;
        frozen.insert(pid);
        return true;
    }
    bool resume(qint64 pid) override
    {
        resumeCalls[pid]++;
        frozen.remove(pid);
        return true;
    }

    QHash<QString, QList<qint64>> running;  // назва процесу -> список PID
    QSet<qint64> frozen;
    QHash<qint64, int> suspendCalls;
    QHash<qint64, int> resumeCalls;
};

#endif // FAKEPORTS_H
