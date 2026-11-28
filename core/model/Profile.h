#ifndef PROFILE_H
#define PROFILE_H

#include <QString>
#include <QStringList>

struct Profile
{
    int id = -1;
    QString name;
    QString icon;
    QStringList blockedDomains;
    QStringList frozenProcesses;  // напр. Discord.exe
};

#endif // PROFILE_H
