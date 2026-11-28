#ifndef LINUXPROCESSCONTROLLER_H
#define LINUXPROCESSCONTROLLER_H

#include "ports/IProcessController.h"

class LinuxProcessController : public IProcessController
{
public:
    QList<qint64> findProcesses(const QString &name) override;
    bool suspend(qint64 pid) override;
    bool resume(qint64 pid) override;
};

#endif // LINUXPROCESSCONTROLLER_H
