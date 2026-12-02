#ifndef INETWORKBLOCKER_H
#define INETWORKBLOCKER_H

#include <QString>
#include <QStringList>

class INetworkBlocker
{
public:
    virtual ~INetworkBlocker() = default;

    virtual bool block(const QStringList &domains) = 0;  // замінює попередній список
    virtual bool unblockAll() = 0;
    virtual bool isBlocked(const QStringList &domains) = 0;  // для сторожа
    virtual QString lastError() const = 0;
};

#endif // INETWORKBLOCKER_H
