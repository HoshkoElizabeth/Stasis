#include <QtTest>

#include "FakePorts.h"
#include "SessionManager.h"

class TestSessionManager : public QObject
{
    Q_OBJECT

private:
    static Profile studyProfile()
    {
        Profile p;
        p.id = 1;
        p.name = "Навчання";
        p.blockedDomains = { "youtube.com", "instagram.com" };
        p.frozenProcesses = { "Discord.exe", "steam.exe" };
        return p;
    }

private slots:
    void activateBlocksAndFreezes()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100, 101 };
        proc.running["steam.exe"] = { 200 };

        SessionManager session(net, proc);
        QVERIFY(session.activate(studyProfile()));

        QVERIFY(session.isActive());
        QCOMPARE(session.activeProfile()->name, QString("Навчання"));
        QCOMPARE(net.blocked, QStringList({ "youtube.com", "instagram.com" }));
        QCOMPARE(proc.frozen, QSet<qint64>({ 100, 101, 200 }));
    }

    void deactivateRestoresEverything()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100 };

        SessionManager session(net, proc);
        session.activate(studyProfile());
        session.deactivate();

        QVERIFY(!session.isActive());
        QVERIFY(net.blocked.isEmpty());
        QVERIFY(proc.frozen.isEmpty());
        QCOMPARE(proc.resumeCalls.value(100), 1);
    }

    void switchingProfileDoesNotDoubleFreeze()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100 };

        SessionManager session(net, proc);
        session.activate(studyProfile());
        session.activate(studyProfile());  // повторна активація = перемикання

        QCOMPARE(proc.suspendCalls.value(100), 2);
        QCOMPARE(proc.resumeCalls.value(100), 1);
        QCOMPARE(session.suspendedCount(), 1);
    }

    void watchdogFreezesNewProcessesAndRepairsHosts()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100 };

        SessionManager session(net, proc);
        session.activate(studyProfile());
        QVERIFY(!session.enforce().changed());

        proc.running["Discord.exe"] << 101;  // Discord запустили знову під час сесії
        net.blocked.clear();                  // хтось відредагував hosts вручну

        const auto result = session.enforce();
        QCOMPARE(result.newlyFrozen, 1);
        QVERIFY(result.hostsRepaired);
        QVERIFY(proc.frozen.contains(101));
        QCOMPARE(net.blocked, studyProfile().blockedDomains);
    }

    void alreadyFrozenAreNotSuspendedTwice()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100 };

        SessionManager session(net, proc);
        session.activate(studyProfile(), QDateTime::currentDateTime(), { 100 });
        QCOMPARE(proc.suspendCalls.value(100), 0);
        QCOMPARE(session.suspendedCount(), 1);
    }

    void pausedAppsCountsProfileEntriesNotProcesses()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100, 101, 102, 103 };
        proc.running["steam.exe"] = { 200, 201 };

        SessionManager session(net, proc);
        session.activate(studyProfile());
        QCOMPARE(session.suspendedCount(), 6);
        QCOMPARE(session.pausedAppCount(), 2);

        proc.running["Discord.exe"] << 104;  // новий процес тієї самої програми
        session.enforce();
        QCOMPARE(session.pausedAppCount(), 2);

        session.deactivate();
        QCOMPARE(session.pausedAppCount(), 0);
    }

    void pausedAppsSkipsEntriesWithoutProcesses()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100, 101 };  // steam не запущений

        SessionManager session(net, proc);
        session.activate(studyProfile());
        QCOMPARE(session.pausedAppCount(), 1);
    }

    void pausedAppsIncludesProcessesFrozenBeforeRestart()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        proc.running["Discord.exe"] = { 100, 101 };
        proc.running["steam.exe"] = { 200 };

        SessionManager session(net, proc);
        session.activate(studyProfile(), QDateTime::currentDateTime(), { 100, 101, 200 });
        QCOMPARE(session.pausedAppCount(), 2);
    }

    void networkFailureKeepsSessionInactive()
    {
        FakeNetworkBlocker net;
        FakeProcessController proc;
        net.failNext = true;

        SessionManager session(net, proc);
        QVERIFY(!session.activate(studyProfile()));
        QVERIFY(!session.isActive());
        QVERIFY(!session.lastError().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestSessionManager)
#include "tst_sessionmanager.moc"
