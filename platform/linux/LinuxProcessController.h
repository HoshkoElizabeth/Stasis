#ifndef LINUXPROCESSCONTROLLER_H
#define LINUXPROCESSCONTROLLER_H

#include "posix/PosixProcessController.h"

class LinuxProcessController : public PosixProcessController
{
public:
    QList<qint64> findProcesses(const QString &name) override;
};

#endif // LINUXPROCESSCONTROLLER_H
