#include <QJsonArray>
#include <QLocalSocket>
#include <QtTest>

#include "Database.h"
#include "FakePorts.h"
#include "ProfileRepository.h"
#include "ScheduleRepository.h"
#include "ServiceController.h"
#include "SessionRepository.h"
#include "protocol/Protocol.h"

class TestServiceController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<Database> db;
    std::unique_ptr<FakeNetworkBlocker> net;
    std::unique_ptr<FakeProcessController> proc;
    std::unique_ptr<SessionManager> session;
    std::unique_ptr<ProfileRepository> profiles;
    std::unique_ptr<SessionRepository> sessions;
    std::unique_ptr<ScheduleRepository> schedules;
    std::unique_ptr<ServiceController> controller;

    QJsonObject call(const QString &cmd, const QJsonObject &params = {})
    {
        return controller->handle({ { "id", 1 }, { "cmd", cmd }, { "params", params } });
    }

    int createProfile()
    {
        Profile p;
        p.name = "Study";
        p.blockedDomains = { "youtube.com" };
        p.frozenProcesses = { "Discord.exe" };
        const QJsonObject reply = call(Protocol::Cmd::SaveProfile, { { "profile", Protocol::toJson(p) } });
        return reply.value("data").toInt();
    }

private slots:
    void init()
    {
        db = std::make_unique<Database>(":memory:", "svc");
        QVERIFY(db->open());
        net = std::make_unique<FakeNetworkBlocker>();
        proc = std::make_unique<FakeProcessController>();
        proc->running["Discord.exe"] = { 42 };
        session = std::make_unique<SessionManager>(*net, *proc);
        profiles = std::make_unique<ProfileRepository>(db->connection());
        sessions = std::make_unique<SessionRepository>(db->connection());
        schedules = std::make_unique<ScheduleRepository>(db->connection());
        controller = std::make_unique<ServiceController>(*session, *profiles, *sessions, *schedules);
    }

    void cleanup()
    {
        controller.reset();
        schedules.reset();
        sessions.reset();
        profiles.reset();
        session.reset();
        proc.reset();
        net.reset();
        db.reset();
    }

    void pingAndUnknownCommand()
    {
        QCOMPARE(call(Protocol::Cmd::Ping).value("data").toString(), QString("pong"));
        QVERIFY(!call("rm -rf").value("ok").toBool());
    }

    void createAndListProfiles()
    {
        QVERIFY(createProfile() > 0);
        const QJsonArray list = call(Protocol::Cmd::ListProfiles).value("data").toArray();
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.first().toObject().value("name").toString(), QString("Study"));
    }

    void emptyNameIsRejected()
    {
        QVERIFY(!call(Protocol::Cmd::SaveProfile, { { "profile", QJsonObject{} } }).value("ok").toBool());
    }

    void activateAndStopRecordsSession()
    {
        const int id = createProfile();
        QSignalSpy spy(controller.get(), &ServiceController::stateChanged);

        const QJsonObject reply = call(Protocol::Cmd::Activate, { { "id", id } });
        QVERIFY(reply.value("ok").toBool());
        QVERIFY(reply.value("data").toObject().value("active").toBool());
        QCOMPARE(net->blocked, QStringList({ "youtube.com" }));
        QVERIFY(proc->frozen.contains(42));

        QVERIFY(call(Protocol::Cmd::Stop).value("ok").toBool());
        QVERIFY(net->blocked.isEmpty());
        QVERIFY(proc->frozen.isEmpty());
        QCOMPARE(spy.count(), 2);

        const auto history = sessions->recent();
        QCOMPARE(history.size(), 1);
        QVERIFY(history.first().isFinished());
    }

    void activeProfileCannotBeDeleted()
    {
        const int id = createProfile();
        call(Protocol::Cmd::Activate, { { "id", id } });
        QVERIFY(!call(Protocol::Cmd::DeleteProfile, { { "id", id } }).value("ok").toBool());
        call(Protocol::Cmd::Stop);
        QVERIFY(call(Protocol::Cmd::DeleteProfile, { { "id", id } }).value("ok").toBool());
    }

    void unknownProfileCannotBeActivated()
    {
        QVERIFY(!call(Protocol::Cmd::Activate, { { "id", 999 } }).value("ok").toBool());
        QVERIFY(!session->isActive());
    }

    void strictModeBlocksStopAndSwitch()
    {
        const int id = createProfile();
        QVERIFY(!call(Protocol::Cmd::Activate, { { "id", id }, { "strict", true } }).value("ok").toBool());

        const QJsonObject reply = call(Protocol::Cmd::Activate, { { "id", id }, { "minutes", 30 }, { "strict", true } });
        QVERIFY(reply.value("ok").toBool());
        QCOMPARE(reply.value("data").toObject().value("strictMinutesLeft").toInt(), 30);

        QVERIFY(!call(Protocol::Cmd::Stop).value("ok").toBool());
        QVERIFY(!call(Protocol::Cmd::Activate, { { "id", id } }).value("ok").toBool());
        QVERIFY(session->isActive());
    }

    void strictSessionSurvivesServiceRestart()
    {
        const int id = createProfile();
        call(Protocol::Cmd::Activate, { { "id", id }, { "minutes", 30 }, { "strict", true } });
        QCOMPARE(proc->suspendCalls.value(42), 1);

        // службу вбили: новий процес, та сама база, процес 42 досі заморожений
        controller.reset();
        session = std::make_unique<SessionManager>(*net, *proc);
        controller = std::make_unique<ServiceController>(*session, *profiles, *sessions, *schedules);
        QVERIFY(!session->isActive());

        const QString log = controller->recover();
        QVERIFY2(log.contains("restored"), qPrintable(log));
        QVERIFY(session->isActive());
        QVERIFY(controller->status().value("strict").toBool());
        QCOMPARE(proc->suspendCalls.value(42), 1);  // не заморожено вдруге
        QVERIFY(!call(Protocol::Cmd::Stop).value("ok").toBool());
    }

    void crashedSessionReleasesProcesses()
    {
        const int id = createProfile();
        call(Protocol::Cmd::Activate, { { "id", id } });
        QVERIFY(proc->frozen.contains(42));

        // друга служба після збою першої: сесія лишилась незавершеною в базі
        SessionManager otherSession(*net, *proc);
        ServiceController other(otherSession, *profiles, *sessions, *schedules);
        other.recover();

        QVERIFY(!proc->frozen.contains(42));
        QVERIFY(sessions->unfinished().isEmpty());
    }

    void watchdogFreezesRelaunchedApp()
    {
        const int id = createProfile();
        call(Protocol::Cmd::Activate, { { "id", id } });
        proc->running["Discord.exe"] << 43;

        QSignalSpy spy(controller.get(), &ServiceController::stateChanged);
        controller->runWatchdog();
        QVERIFY(proc->frozen.contains(43));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(controller->status().value("suspendedCount").toInt(), 2);
        QCOMPARE(controller->status().value("pausedApps").toInt(), 1);  // обидва PID — Discord
    }

    void scheduleStartsSessionOncePerDay()
    {
        const int profileId = createProfile();
        Schedule s;
        s.profileId = profileId;
        s.days = 0x7F;
        s.startMinute = 9 * 60;
        s.durationMinutes = 60;
        QVERIFY(call(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(s) } }).value("ok").toBool());

        const QDateTime nineThirty(QDate::currentDate(), QTime(9, 30));
        controller->checkSchedules(nineThirty);
        QVERIFY(session->isActive());
        QCOMPARE(controller->status().value("source").toString(), QString("schedule"));

        call(Protocol::Cmd::Stop);
        controller->checkSchedules(nineThirty.addSecs(60));
        QVERIFY(!session->isActive());  // користувач зупинив — сьогодні вже не вмикаємо
    }

    void plannerAgendaAndOverlap()
    {
        const int profileId = createProfile();
        const QDate tomorrow = QDate::currentDate().addDays(1);

        Schedule once;
        once.profileId = profileId;
        once.date = tomorrow;
        once.startMinute = 14 * 60;
        once.durationMinutes = 90;
        QVERIFY(call(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(once) } }).value("ok").toBool());

        once.startMinute = 15 * 60;  // перетинається з 14:00-15:30
        const QJsonObject clash = call(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(once) } });
        QVERIFY(!clash.value("ok").toBool());
        QVERIFY(clash.value("error").toString().contains("Overlaps"));

        const QJsonArray agenda = call(Protocol::Cmd::Agenda, { { "from", tomorrow.toString(Qt::ISODate) },
                                                                { "to", tomorrow.toString(Qt::ISODate) } })
                                      .value("data").toArray();
        QCOMPARE(agenda.size(), 1);
        QCOMPARE(agenda.first().toObject().value("profileName").toString(), QString("Study"));
        QVERIFY(agenda.first().toObject().value("oneTime").toBool());
    }

    void invalidScheduleIsRejected()
    {
        Schedule s;
        s.profileId = createProfile();
        s.days = 0;
        QVERIFY(!call(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(s) } }).value("ok").toBool());
    }

    void statsByDayWithStreak()
    {
        const int profileId = createProfile();
        const QDateTime now(QDate::currentDate(), QTime(12, 0));
        for (int back : { 0, 1, 2 }) {
            const QDateTime start = now.addDays(-back).addSecs(-3600);
            sessions->finish(sessions->start(profileId, start), start.addSecs(40 * 60));
        }

        const QJsonObject stats = controller->stats(7, now);
        QCOMPARE(stats.value("days").toArray().size(), 3);
        QCOMPARE(stats.value("todaySecs").toInteger(), qint64(40 * 60));
        QCOMPARE(stats.value("weekSecs").toInteger(), qint64(3 * 40 * 60));
        QCOMPARE(stats.value("currentStreak").toInt(), 3);
        QCOMPARE(stats.value("longestStreak").toInt(), 3);
    }

    void socketRoundTrip()
    {
        const QString name = "stasis-test-" + QString::number(QCoreApplication::applicationPid());
        QVERIFY2(controller->listen(name), qPrintable(controller->lastError()));

        QLocalSocket client;
        client.connectToServer(name);
        QVERIFY(client.waitForConnected(2000));

        client.write(Protocol::encode({ { "id", 7 }, { "cmd", Protocol::Cmd::Ping } }));
        QByteArray buffer;
        QList<QJsonObject> replies;
        QTRY_VERIFY_WITH_TIMEOUT((buffer += client.readAll(),
                                  replies << Protocol::takeMessages(buffer),
                                  !replies.isEmpty()), 2000);
        QCOMPARE(replies.first().value("id").toInt(), 7);
        QCOMPARE(replies.first().value("data").toString(), QString("pong"));
    }
};

QTEST_GUILESS_MAIN(TestServiceController)
#include "tst_servicecontroller.moc"
