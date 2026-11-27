#ifndef INETWORKBLOCKER_H
#define INETWORKBLOCKER_H

#include <QString>
#include <QStringList>

// ПОРТ (інтерфейс): що ядро вміє просити в мережевого адаптера.
// Як саме це зроблено на конкретній ОС, ядро не знає.
class INetworkBlocker
{
public:
    virtual ~INetworkBlocker() = default;

    // Заблокувати список доменів (замінює попередній список)
    virtual bool block(const QStringList &domains) = 0;

    // Зняти всі блокування, які поставив Stasis
    virtual bool unblockAll() = 0;

    // Текст останньої помилки (для показу користувачу)
    virtual QString lastError() const = 0;
};

#endif // INETWORKBLOCKER_H
