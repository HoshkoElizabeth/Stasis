#include <QtTest>

#include "protocol/Protocol.h"

class TestProtocol : public QObject
{
    Q_OBJECT

private slots:
    void profileSurvivesJson()
    {
        Profile p;
        p.id = 3;
        p.name = QString::fromUtf8("Курсова");
        p.icon = QString::fromUtf8("📚");
        p.blockedDomains = { "youtube.com" };
        p.frozenProcesses = { "Discord.exe", "steam.exe" };

        const Profile back = Protocol::profileFromJson(Protocol::toJson(p));
        QCOMPARE(back.id, 3);
        QCOMPARE(back.name, p.name);
        QCOMPARE(back.icon, p.icon);
        QCOMPARE(back.blockedDomains, p.blockedDomains);
        QCOMPARE(back.frozenProcesses, p.frozenProcesses);
    }

    void splitsMessagesAndKeepsTail()
    {
        QByteArray buffer = Protocol::encode({ { "id", 1 } }) + Protocol::encode({ { "id", 2 } }) + "{\"id\":";
        const auto messages = Protocol::takeMessages(buffer);
        QCOMPARE(messages.size(), 2);
        QCOMPARE(messages[1].value("id").toInt(), 2);
        QCOMPARE(buffer, QByteArray("{\"id\":"));
    }
};

QTEST_GUILESS_MAIN(TestProtocol)
#include "tst_protocol.moc"
