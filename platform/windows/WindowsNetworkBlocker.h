#ifndef WINDOWSNETWORKBLOCKER_H
#define WINDOWSNETWORKBLOCKER_H

#include "common/HostsNetworkBlocker.h"

class WindowsNetworkBlocker : public HostsNetworkBlocker
{
protected:
    QString hostsPath() const override;
    void flushDnsCache() override;
};

#endif // WINDOWSNETWORKBLOCKER_H
