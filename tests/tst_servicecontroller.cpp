#include <QJsonArray>
#include <QLocalSocket>
#include <QtTest>

#include "Database.h"
#include "FakePorts.h"
#include "ProfileRepository.h"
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
        controller = std::make_unique<ServiceController>(*session, *profiles, *sessions);
    }

    void cleanup()
    {
        controller.reset();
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
