#ifndef IPROCESSCONTROLLER_H
#define IPROCESSCONTROLLER_H

#include <QList>
#include <QString>

class IProcessController
{
public:
    virtual ~IProcessController() = default;

    virtual QList<qint64> findProcesses(const QString &name) = 0;
    virtual bool suspend(qint64 pid) = 0;
    virtual bool resume(qint64 pid) = 0;
};

#endif // IPROCESSCONTROLLER_H
