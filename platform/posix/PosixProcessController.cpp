#include "PosixProcessController.h"

#include <signal.h>
#include <sys/types.h>

bool PosixProcessController::suspend(qint64 pid)
{
    return ::kill(static_cast<pid_t>(pid), SIGSTOP) == 0;
}

bool PosixProcessController::resume(qint64 pid)
{
    return ::kill(static_cast<pid_t>(pid), SIGCONT) == 0;
}
