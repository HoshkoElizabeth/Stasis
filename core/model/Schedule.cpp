#include "Schedule.h"

#include <algorithm>

namespace Planner {

QList<PlannedSession> occurrences(const QList<Schedule> &schedules, const QDate &from, const QDate &to)
{
    QList<PlannedSession> result;
    for (const Schedule &s : schedules) {
        if (!s.enabled)
            continue;
        for (QDate day = from; day <= to; day = day.addDays(1)) {
            if (!s.coversDay(day))
                continue;
            PlannedSession p;
            p.scheduleId = s.id;
            p.profileId = s.profileId;
            p.start = s.startOn(day);
            p.end = p.start.addSecs(qint64(s.durationMinutes) * 60);
            p.strict = s.strict;
            p.oneTime = s.isOneTime();
            result << p;
        }
    }
    std::sort(result.begin(), result.end(),
              [](const PlannedSession &a, const PlannedSession &b) { return a.start < b.start; });
    return result;
}

PlannedSession findConflict(const Schedule &candidate, const QList<Schedule> &existing, const QDate &today)
{
    // щотижневі розклади достатньо перевірити на тижні; разові — на їхню дату
    const QDate from = candidate.isOneTime() ? candidate.date.addDays(-1) : today.addDays(-1);
    const QDate to = candidate.isOneTime() ? candidate.date : today.addDays(7);

    QList<Schedule> others;
    for (const Schedule &s : existing)
        if (s.id != candidate.id || candidate.id < 0)
            others << s;

    Schedule probe = candidate;
    probe.enabled = true;
    const auto mine = occurrences({ probe }, from, to);
    const auto theirs = occurrences(others, from, to);
    for (const PlannedSession &a : mine)
        for (const PlannedSession &b : theirs)
            if (a.start < b.end && b.start < a.end)
                return b;
    return {};
}

} // namespace Planner
