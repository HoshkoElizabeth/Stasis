#include <QtTest>

#include "stats/UsageStats.h"

using namespace UsageStats;

class TestUsageStats : public QObject
{
    Q_OBJECT

private:
    static QDate day(int offset) { return QDate(2026, 12, 1).addDays(offset); }

private slots:
    void sessionIsSplitAtMidnight()
    {
        const QDateTime start(day(0), QTime(23, 0));
        const DailySecs days = splitByDay({ { start, start.addSecs(2 * 3600) } });
        QCOMPARE(days.value(day(0)), qint64(3600));
        QCOMPARE(days.value(day(1)), qint64(3600));
    }

    void levelsGrowWithTime()
    {
        QCOMPARE(level(0), 0);
        QCOMPARE(level(10 * 60), 1);
        QCOMPARE(level(45 * 60), 2);
        QCOMPARE(level(2 * 3600), 3);
        QCOMPARE(level(5 * 3600), 4);
    }

    void streaks()
    {
        DailySecs days;
        for (int i : { 0, 1, 2, 4, 5, 6, 7, 8 })
            days[day(i)] = 3600;
        days[day(3)] = 5 * 60;  // замало, серія обривається

        QCOMPARE(longestStreak(days), 5);
        QCOMPARE(currentStreak(days, day(8)), 5);
        QCOMPARE(currentStreak(days, day(9)), 5);   // сьогодні ще не сідала — серія жива
        QCOMPARE(currentStreak(days, day(10)), 0);  // вчора пропустила
    }
};

QTEST_GUILESS_MAIN(TestUsageStats)
#include "tst_usagestats.moc"
