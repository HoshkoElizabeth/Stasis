#include "ServiceLauncher.h"

#include <QCoreApplication>
#include <QDir>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

namespace ServiceLauncher {

// "runas" показує вікно UAC
bool launch(QString *error)
{
    const std::wstring path = QDir::toNativeSeparators(servicePath()).toStdWString();
    const std::wstring dir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath()).toStdWString();

    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.lpVerb = L"runas";
    info.lpFile = path.c_str();
    info.lpDirectory = dir.c_str();
    info.nShow = SW_HIDE;

    if (ShellExecuteExW(&info))
        return true;

    if (error)
        *error = GetLastError() == ERROR_CANCELLED
                     ? QObject::tr("Start was cancelled in the User Account Control prompt")
                     : QObject::tr("Could not start the service (code %1)").arg(GetLastError());
    return false;
}

} // namespace ServiceLauncher
