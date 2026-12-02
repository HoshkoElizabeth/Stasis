#include "ScheduleRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

ScheduleRepository::ScheduleRepository(QSqlDatabase db)
    : m_db(db)
{
}

QList<Schedule> ScheduleRepository::all() const
{
    QList<Schedule> result;
    QSqlQuery query(m_db);
    query.exec("SELECT id, profile_id, days, start_minute, duration_minutes, strict, enabled, date "
               "FROM schedules ORDER BY start_minute");
    while (query.next()) {
        Schedule s;
        s.id = query.value(0).toInt();
        s.profileId = query.value(1).toInt();
        s.days = query.value(2).toInt();
        s.startMinute = query.value(3).toInt();
        s.durationMinutes = query.value(4).toInt();
        s.strict = query.value(5).toInt() != 0;
        s.enabled = query.value(6).toInt() != 0;
        s.date = QDate::fromString(query.value(7).toString(), Qt::ISODate);
        result << s;
    }
    return result;
}

int ScheduleRepository::save(const Schedule &s)
{
    QSqlQuery query(m_db);
    if (s.id < 0)
        query.prepare("INSERT INTO schedules (profile_id, days, start_minute, duration_minutes, strict, "
                      "enabled, date) VALUES (?, ?, ?, ?, ?, ?, ?)");
    else
        query.prepare("UPDATE schedules SET profile_id = ?, days = ?, start_minute = ?, "
                      "duration_minutes = ?, strict = ?, enabled = ?, date = ? WHERE id = ?");
    query.addBindValue(s.profileId);
    query.addBindValue(s.days);
    query.addBindValue(s.startMinute);
    query.addBindValue(s.durationMinutes);
    query.addBindValue(s.strict ? 1 : 0);
    query.addBindValue(s.enabled ? 1 : 0);
    query.addBindValue(s.isOneTime() ? QVariant(s.date.toString(Qt::ISODate)) : QVariant());
    if (s.id >= 0)
        query.addBindValue(s.id);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return -1;
    }
    return s.id >= 0 ? s.id : query.lastInsertId().toInt();
}

bool ScheduleRepository::remove(int id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM schedules WHERE id = ?");
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected() > 0;
}
