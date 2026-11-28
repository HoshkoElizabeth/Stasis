#include "LinuxNetworkBlocker.h"

#include <QProcess>
#include <QStandardPaths>

QString LinuxNetworkBlocker::hostsPath() const
{
    return QStringLiteral("/etc/hosts");
}

void LinuxNetworkBlocker::flushDnsCache()
{
    // У дистрибутивах із systemd-resolved кеш скидається так.
    // Якщо resolvectl немає, кешу DNS зазвичай теж немає, і нічого робити не треба.
    if (!QStandardPaths::findExecutable("resolvectl").isEmpty())
        QProcess::execute("resolvectl", { "flush-caches" });
}
