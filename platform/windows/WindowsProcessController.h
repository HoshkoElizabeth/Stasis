#ifndef WINDOWSPROCESSCONTROLLER_H
#define WINDOWSPROCESSCONTROLLER_H

#include "ports/IProcessController.h"

// немає аналога SIGSTOP, тому призупиняємо кожен потік
class WindowsProcessController : public IProcessController
{
public:
    QList<qint64> findProcesses(const QString &name) override;
    bool suspend(qint64 pid) override;
    bool resume(qint64 pid) override;

private:
    bool setSuspended(qint64 pid, bool suspend);
};

#endif // WINDOWSPROCESSCONTROLLER_H
