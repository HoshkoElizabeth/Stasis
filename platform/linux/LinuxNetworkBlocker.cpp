#include "LinuxNetworkBlocker.h"

#include <QProcess>
#include <QStandardPaths>

QString LinuxNetworkBlocker::hostsPath() const
{
    return QStringLiteral("/etc/hosts");
}

void LinuxNetworkBlocker::flushDnsCache()
{
    // без systemd-resolved кешу зазвичай немає
    if (!QStandardPaths::findExecutable("resolvectl").isEmpty())
        QProcess::execute("resolvectl", { "flush-caches" });
}
