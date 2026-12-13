#ifndef WINDOWSNETWORKBLOCKER_H
#define WINDOWSNETWORKBLOCKER_H

#include "common/HostsNetworkBlocker.h"

class WindowsNetworkBlocker : public HostsNetworkBlocker
{
protected:
    QString hostsPath() const override;
    void flushDnsCache() override;
    void dropBrowserConnections() override;
    void setQuicBlocked(bool blocked) override;
};

#endif // WINDOWSNETWORKBLOCKER_H
