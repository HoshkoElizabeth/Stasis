#include "WindowsProcessController.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>

QList<qint64> WindowsProcessController::findProcesses(const QString &name)
{
    QList<qint64> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return pids;

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snap, &entry)) {
        do {
            if (QString::fromWCharArray(entry.szExeFile).compare(name, Qt::CaseInsensitive) == 0)
                pids << static_cast<qint64>(entry.th32ProcessID);
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return pids;
}

bool WindowsProcessController::suspend(qint64 pid)
{
    return setSuspended(pid, true);
}

bool WindowsProcessController::resume(qint64 pid)
{
    return setSuspended(pid, false);
}

bool WindowsProcessController::setSuspended(qint64 pid, bool suspend)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return false;

    int handled = 0;
    THREADENTRY32 entry;
    entry.dwSize = sizeof(entry);
    if (Thread32First(snap, &entry)) {
        do {
            if (static_cast<qint64>(entry.th32OwnerProcessID) != pid)
                continue;
            HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME, FALSE, entry.th32ThreadID);
            if (!thread)
                continue;
            const DWORD result = suspend ? SuspendThread(thread) : ResumeThread(thread);
            if (result != static_cast<DWORD>(-1))
                ++handled;
            CloseHandle(thread);
        } while (Thread32Next(snap, &entry));
    }
    CloseHandle(snap);
    return handled > 0;
}
