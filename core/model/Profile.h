#ifndef PROFILE_H
#define PROFILE_H

#include <QString>
#include <QStringList>

// Профіль — окремий "простір" під задачу (Навчання, Робота, Відпочинок).
// Кожен профіль має власний набір системних правил.
struct Profile
{
    int id = -1;
    QString name;
    QStringList blockedDomains;   // сайти, заблоковані на рівні ОС
    QStringList frozenProcesses;  // назви процесів для призупинення (напр. Discord.exe)
};

#endif // PROFILE_H
