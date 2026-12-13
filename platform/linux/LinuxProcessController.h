#ifndef LINUXPROCESSCONTROLLER_H
#define LINUXPROCESSCONTROLLER_H

#include "posix/PosixProcessController.h"

class LinuxProcessController : public PosixProcessController
{
public:
    // name — назва процесу/бінарника або ідентифікатор .desktop (org.gnome.Maps)
    QList<qint64> findProcesses(const QString &name) override;

    // ідентифікатор програми з рядка /proc/<pid>/cgroup; порожній, якщо це не програма
    static QString appIdFromCgroup(const QString &cgroupLine);
};

#endif // LINUXPROCESSCONTROLLER_H
