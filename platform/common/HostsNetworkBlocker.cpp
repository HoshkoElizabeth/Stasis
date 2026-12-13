#include "HostsNetworkBlocker.h"
#include "HostsFile.h"

#include <QFile>

bool HostsNetworkBlocker::block(const QStringList &domains)
{
    QString content;
    if (!readHosts(content))
        return false;
    if (!writeHosts(HostsFile::applyBlock(content, domains)))
        return false;
    flushDnsCache();
    setQuicBlocked(true);
    dropBrowserConnections();
    return true;
}

bool HostsNetworkBlocker::unblockAll()
{
    setQuicBlocked(false);  // правило могло лишитися після аварійного завершення

    QString content;
    if (!readHosts(content))
        return false;
    if (!HostsFile::hasBlock(content))
        return true;  // нічого не заблоковано — нічого не робимо
    if (!writeHosts(HostsFile::removeBlock(content)))
        return false;
    flushDnsCache();
    return true;
}

bool HostsNetworkBlocker::isBlocked(const QStringList &domains)
{
    QString content;
    return readHosts(content) && HostsFile::isBlocked(content, domains);
}

bool HostsNetworkBlocker::readHosts(QString &content)
{
    QFile file(hostsPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_lastError = "Не вдалося прочитати hosts: " + file.errorString();
        return false;
    }
    content = QString::fromUtf8(file.readAll());
    return true;
}

bool HostsNetworkBlocker::writeHosts(const QString &content)
{
    QFile file(hostsPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        m_lastError = "Немає доступу до запису hosts (потрібні права адміністратора): "
                      + file.errorString();
        return false;
    }
    file.write(content.toUtf8());
    return true;
}
