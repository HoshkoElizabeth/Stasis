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

        // Заморожено й розморожено однакову кількість разів, лічильник Windows не "зависне"
        QCOMPARE(proc.suspendCalls.value(100), 2);
        QCOMPARE(proc.resumeCalls.value(100), 1);
        QCOMPARE(session.suspendedCount(), 1);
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
