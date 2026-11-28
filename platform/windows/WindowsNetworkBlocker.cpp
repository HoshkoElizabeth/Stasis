#include "WindowsNetworkBlocker.h"

#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>

QString WindowsNetworkBlocker::hostsPath() const
{
    // Windows може стояти не на C:
    const QString systemRoot =
        QProcessEnvironment::systemEnvironment().value("SystemRoot", "C:/Windows");
    return QDir::fromNativeSeparators(systemRoot) + "/System32/drivers/etc/hosts";
}

void WindowsNetworkBlocker::flushDnsCache()
{
    QProcess::execute("ipconfig", { "/flushdns" });
}
