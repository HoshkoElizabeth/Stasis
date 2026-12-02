#include <QtTest>

#include "model/Schedule.h"

class TestSchedule : public QObject
{
    Q_OBJECT

private:
    // 30.11.2026 — понеділок
    static QDateTime at(int day, int hour, int minute)
    {
        return QDateTime(QDate(2026, 11, 30).addDays(day), QTime(hour, minute));
    }

private slots:
    void weekdayWindow()
    {
        Schedule s;
        s.days = 0b0011111;  // пн-пт
        s.startMinute = 9 * 60;
        s.durationMinutes = 120;

        QCOMPARE(s.minutesLeftAt(at(0, 8, 59)), 0);
        QCOMPARE(s.minutesLeftAt(at(0, 9, 0)), 120);
        QCOMPARE(s.minutesLeftAt(at(0, 10, 30)), 30);
        QCOMPARE(s.minutesLeftAt(at(0, 11, 0)), 0);
        QCOMPARE(s.minutesLeftAt(at(5, 9, 30)), 0);  // субота
    }

    void windowAcrossMidnight()
    {
        Schedule s;
        s.days = 1 << 6;  // лише неділя
        s.startMinute = 23 * 60;
        s.durationMinutes = 120;

        QCOMPARE(s.minutesLeftAt(at(6, 23, 30)), 90);   // неділя
        QCOMPARE(s.minutesLeftAt(at(7, 0, 30)), 30);    // уже понеділок, вікно з неділі
        QCOMPARE(s.minutesLeftAt(at(7, 23, 30)), 0);    // понеділок не вибраний
    }

    void oneTimeSessionOnlyOnItsDate()
    {
        Schedule s;
        s.date = QDate(2026, 12, 2);  // середа
        s.startMinute = 14 * 60;
        s.durationMinutes = 120;
        QCOMPARE(s.minutesLeftAt(at(2, 15, 0)), 60);
        QCOMPARE(s.minutesLeftAt(at(9, 15, 0)), 0);  // наступна середа — ні
    }

    void agendaListsWeekInOrder()
    {
        Schedule daily;
        daily.id = 1;
        daily.profileId = 10;
        daily.days = 0b0011111;
        daily.startMinute = 9 * 60;
        daily.durationMinutes = 120;

        Schedule once;
        once.id = 2;
        once.profileId = 20;
        once.date = QDate(2026, 12, 1);
        once.startMinute = 7 * 60;
        once.durationMinutes = 60;

        const auto week = Planner::occurrences({ daily, once }, at(0, 0, 0).date(), at(6, 0, 0).date());
        QCOMPARE(week.size(), 6);
        QCOMPARE(week[1].profileId, 20);           // вівторок 7:00 раніше за вівторок 9:00
        QCOMPARE(week[1].start, at(1, 7, 0));
        QVERIFY(week[1].oneTime);
    }

    void overlapIsDetected()
    {
        Schedule daily;
        daily.id = 1;
        daily.profileId = 10;
        daily.days = 0x7F;
        daily.startMinute = 9 * 60;
        daily.durationMinutes = 120;

        Schedule clash;
        clash.profileId = 20;
        clash.date = QDate(2026, 12, 3);
        clash.startMinute = 10 * 60;
        clash.durationMinutes = 30;
        QCOMPARE(Planner::findConflict(clash, { daily }, QDate(2026, 11, 30)).scheduleId, 1);

        clash.startMinute = 11 * 60;  // одразу після — без перетину
        QCOMPARE(Planner::findConflict(clash, { daily }, QDate(2026, 11, 30)).scheduleId, -1);

        daily.durationMinutes = 60;  // редагування себе самого — не конфлікт
        QCOMPARE(Planner::findConflict(daily, { daily }, QDate(2026, 11, 30)).scheduleId, -1);
    }

    void disabledNeverFires()
    {
        Schedule s;
        s.days = 0x7F;
        s.startMinute = 0;
        s.durationMinutes = 24 * 60;
        s.enabled = false;
        QCOMPARE(s.minutesLeftAt(at(0, 12, 0)), 0);
    }
};

QTEST_GUILESS_MAIN(TestSchedule)
#include "tst_schedule.moc"
