#ifndef HOSTSNETWORKBLOCKER_H
#define HOSTSNETWORKBLOCKER_H

#include "ports/INetworkBlocker.h"

// Блокування через файл hosts. Логіка однакова на всіх ОС,
// а різниться лише шлях до файлу і спосіб скинути DNS-кеш.
// Тому ці дві речі — віртуальні методи, які перевизначає кожна платформа.
class HostsNetworkBlocker : public INetworkBlocker
{
public:
    bool block(const QStringList &domains) override;
    bool unblockAll() override;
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
