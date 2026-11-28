#ifndef LINUXNETWORKBLOCKER_H
#define LINUXNETWORKBLOCKER_H

#include "common/HostsNetworkBlocker.h"

class LinuxNetworkBlocker : public HostsNetworkBlocker
{
protected:
    QString hostsPath() const override;
    void flushDnsCache() override;
};

#endif // LINUXNETWORKBLOCKER_H
