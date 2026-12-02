#ifndef SCHEDULEREPOSITORY_H
#define SCHEDULEREPOSITORY_H

#include <QList>
#include <QSqlDatabase>

#include "model/Schedule.h"

class ScheduleRepository
{
public:
    explicit ScheduleRepository(QSqlDatabase db);

    QList<Schedule> all() const;
    int save(const Schedule &schedule);  // id == -1 → новий
    bool remove(int id);
    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // SCHEDULEREPOSITORY_H
