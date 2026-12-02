#include "UsageStats.h"

namespace UsageStats {

DailySecs splitByDay(const QList<Interval> &intervals)
{
    DailySecs days;
    for (const Interval &interval : intervals) {
        QDateTime cursor = interval.start;
        while (cursor < interval.end) {
            const QDateTime midnight(cursor.date().addDays(1), QTime(0, 0));
            const QDateTime pieceEnd = qMin(midnight, interval.end);
            days[cursor.date()] += cursor.secsTo(pieceEnd);
            cursor = pieceEnd;
        }
    }
    return days;
}

int level(qint64 secs)
{
    if (secs <= 0)
        return 0;
    if (secs < 30 * 60)
        return 1;
    if (secs < 90 * 60)
        return 2;
    if (secs < 3 * 3600)
        return 3;
    return 4;
}

int currentStreak(const DailySecs &days, const QDate &today)
{
    QDate day = today;
    if (days.value(day) < kStreakMinSecs)
        day = day.addDays(-1);

    int streak = 0;
    while (days.value(day) >= kStreakMinSecs) {
        ++streak;
        day = day.addDays(-1);
    }
    return streak;
}

int longestStreak(const DailySecs &days)
{
    int best = 0, run = 0;
    QDate previous;
    for (auto it = days.cbegin(); it != days.cend(); ++it) {
        if (it.value() < kStreakMinSecs) {
            run = 0;
            continue;
        }
        run = (previous.isValid() && previous.addDays(1) == it.key() && run > 0) ? run + 1 : 1;
        previous = it.key();
        best = qMax(best, run);
    }
    return best;
}

} // namespace UsageStats
