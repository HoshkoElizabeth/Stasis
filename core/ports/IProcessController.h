#ifndef IPROCESSCONTROLLER_H
#define IPROCESSCONTROLLER_H

#include <QList>
#include <QString>

// ПОРТ (інтерфейс): керування процесами ОС.
// Windows: SuspendThread/ResumeThread. Linux: сигнали SIGSTOP/SIGCONT.
class IProcessController
{
public:
    virtual ~IProcessController() = default;

    // Знайти ID усіх запущених процесів із такою назвою
    virtual QList<qint64> findProcesses(const QString &name) = 0;

    // Призупинити / відновити процес
    virtual bool suspend(qint64 pid) = 0;
    virtual bool resume(qint64 pid) = 0;
};

#endif // IPROCESSCONTROLLER_H
