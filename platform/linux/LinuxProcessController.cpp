#include "LinuxProcessController.h"

#include <QDir>
#include <QFile>

#include <signal.h>
#include <sys/types.h>

QList<qint64> LinuxProcessController::findProcesses(const QString &name)
{
    // Ядро Linux зберігає в /proc/<pid>/comm лише перші 15 символів назви
    const QString wanted = name.left(15);

    QList<qint64> pids;
    const QStringList entries = QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool isNumber = false;
        const qint64 pid = entry.toLongLong(&isNumber);
        if (!isNumber)
            continue;

        QFile comm("/proc/" + entry + "/comm");
        if (!comm.open(QIODevice::ReadOnly))
            continue;
        if (QString::fromUtf8(comm.readAll()).trimmed() == wanted)
            pids << pid;
    }
    return pids;
}

bool LinuxProcessController::suspend(qint64 pid)
{
    return ::kill(static_cast<pid_t>(pid), SIGSTOP) == 0;
}

bool LinuxProcessController::resume(qint64 pid)
{
    return ::kill(static_cast<pid_t>(pid), SIGCONT) == 0;
}
