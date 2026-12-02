#ifndef USAGESTATS_H
#define USAGESTATS_H

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QMap>

// час у середовищах по днях, як графік комітів на GitHub
namespace UsageStats {

constexpr qint64 kStreakMinSecs = 15 * 60;  // день зараховується в серію від 15 хв

using DailySecs = QMap<QDate, qint64>;

struct Interval
{
    QDateTime start;
    QDateTime end;
};

// розбиває сесії по днях (сесія 23:00-01:00 дає по годині двом дням)
DailySecs splitByDay(const QList<Interval> &intervals);

// рівень кольору квадратика: 0 — порожньо ... 4 — найтемніший
int level(qint64 secs);

// серія днів поспіль; сьогодні ще не зараховане не обриває серію
int currentStreak(const DailySecs &days, const QDate &today);
int longestStreak(const DailySecs &days);

} // namespace UsageStats

#endif // USAGESTATS_H
