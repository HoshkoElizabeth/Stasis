#ifndef HOSTSNETWORKBLOCKER_H
#define HOSTSNETWORKBLOCKER_H

#include "ports/INetworkBlocker.h"

// спільна логіка; платформи задають шлях до hosts і скидання DNS
class HostsNetworkBlocker : public INetworkBlocker
{
public:
    bool block(const QStringList &domains) override;
    bool unblockAll() override;
    bool isBlocked(const QStringList &domains) override;
    QString lastError() const override { return m_lastError; }

protected:
    virtual QString hostsPath() const = 0;
    virtual void flushDnsCache() = 0;

private:
    bool readHosts(QString &content);
    bool writeHosts(const QString &content);

    QString m_lastError;
};

#endif // HOSTSNETWORKBLOCKER_H
