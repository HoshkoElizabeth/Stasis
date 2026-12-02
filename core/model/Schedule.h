#ifndef SCHEDULE_H
#define SCHEDULE_H

#include <QDateTime>
#include <QList>

// запланована сесія: щотижнева (days) або разова (date)
struct Schedule
{
    int id = -1;
    int profileId = -1;
    int days = 0;            // біти: 0 = пн ... 6 = нд
    QDate date;              // якщо задано — разова сесія, days ігнорується
    int startMinute = 0;     // хвилин від півночі
    int durationMinutes = 60;
    bool strict = false;
    bool enabled = true;

    bool isOneTime() const { return date.isValid(); }
    bool coversDay(const QDate &day) const
    {
        return isOneTime() ? day == date : (days & (1 << (day.dayOfWeek() - 1)));
    }

    QDateTime startOn(const QDate &day) const
    {
        return QDateTime(day, QTime(0, 0)).addSecs(qint64(startMinute) * 60);
    }

    // скільки хвилин лишилось у вікні; 0 — зараз поза вікном
    int minutesLeftAt(const QDateTime &now) const
    {
        if (!enabled)
            return 0;
        // вікно могло початися вчора (напр. 23:00 на 2 год)
        for (int offset : { 0, -1 }) {
            const QDate day = now.date().addDays(offset);
            if (!coversDay(day))
                continue;
            const QDateTime start = startOn(day);
            const QDateTime end = start.addSecs(qint64(durationMinutes) * 60);
            if (now >= start && now < end)
                return int((now.secsTo(end) + 59) / 60);
        }
        return 0;
    }
};

// конкретний запуск у календарі
struct PlannedSession
{
    int scheduleId = -1;
    int profileId = -1;
    QDateTime start;
    QDateTime end;
    bool strict = false;
    bool oneTime = false;
};

namespace Planner {

// усі запуски розкладів у днях [from, to], відсортовані за часом
QList<PlannedSession> occurrences(const QList<Schedule> &schedules, const QDate &from, const QDate &to);

// перший запланований запуск, з яким перетинається candidate (scheduleId = -1, якщо немає)
PlannedSession findConflict(const Schedule &candidate, const QList<Schedule> &existing,
                            const QDate &today = QDate::currentDate());

} // namespace Planner

#endif // SCHEDULE_H
