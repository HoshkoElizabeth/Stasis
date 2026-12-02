#ifndef POSIXPROCESSCONTROLLER_H
#define POSIXPROCESSCONTROLLER_H

#include "ports/IProcessController.h"

// SIGSTOP/SIGCONT для Unix-подібних ОС (зараз Linux); пошук процесів у кожної ОС свій
class PosixProcessController : public IProcessController
{
public:
    bool suspend(qint64 pid) override;
    bool resume(qint64 pid) override;
};

#endif // POSIXPROCESSCONTROLLER_H
