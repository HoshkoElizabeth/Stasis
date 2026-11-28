#include <QSqlQuery>
#include <QtTest>

#include "Database.h"
#include "ProfileRepository.h"
#include "SessionRepository.h"

class TestStorage : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<Database> db;

    static Profile sample()
    {
        Profile p;
        p.name = QString::fromUtf8("Навчання");
        p.icon = "S";
        p.blockedDomains = { "youtube.com", "tiktok.com" };
        p.frozenProcesses = { "Discord.exe" };
        return p;
    }

private slots:
    void init()
    {
        db = std::make_unique<Database>(":memory:", "test");
        QVERIFY2(db->open(), qPrintable(db->lastError()));
    }

    void cleanup() { db.reset(); }

    void saveAndLoadProfile()
    {
        ProfileRepository repo(db->connection());
        QVERIFY(repo.isEmpty());

        const int id = repo.save(sample());
        QVERIFY(id > 0);

        const auto loaded = repo.find(id);
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->name, QString::fromUtf8("Навчання"));
        QCOMPARE(loaded->blockedDomains, QStringList({ "youtube.com", "tiktok.com" }));
        QCOMPARE(loaded->frozenProcesses, QStringList({ "Discord.exe" }));
    }

    void updateReplacesRules()
    {
        ProfileRepository repo(db->connection());
        Profile p = sample();
        p.id = repo.save(p);

        p.blockedDomains = { "reddit.com" };
        p.frozenProcesses.clear();
        QCOMPARE(repo.save(p), p.id);

        const auto loaded = repo.find(p.id);
        QCOMPARE(loaded->blockedDomains, QStringList({ "reddit.com" }));
        QVERIFY(loaded->frozenProcesses.isEmpty());
        QCOMPARE(repo.all().size(), 1);
    }

    void duplicateNameIsRejected()
    {
        ProfileRepository repo(db->connection());
        QVERIFY(repo.save(sample()) > 0);
        QCOMPARE(repo.save(sample()), -1);
        QCOMPARE(repo.all().size(), 1);
    }

    void removeDeletesRules()
    {
        ProfileRepository repo(db->connection());
        const int id = repo.save(sample());
        QVERIFY(repo.remove(id));
        QVERIFY(repo.isEmpty());

        QSqlQuery query(db->connection());
        query.exec("SELECT COUNT(*) FROM blocked_domains");
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 0);
    }

    void sessionDurationIsCounted()
    {
        ProfileRepository profiles(db->connection());
        SessionRepository sessions(db->connection());
        const int profileId = profiles.save(sample());

        const QDateTime start(QDate(2026, 12, 1), QTime(10, 0));
        const int id = sessions.start(profileId, start);
        QVERIFY(id > 0);
        QVERIFY(sessions.finish(id, start.addSecs(25 * 60)));
        QVERIFY(!sessions.finish(id, start.addSecs(30 * 60)));

        QCOMPARE(sessions.totalFocusSecs(), qint64(25 * 60));
        const auto list = sessions.recent();
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.first().durationSecs(), qint64(25 * 60));
    }

    void unfinishedSessionsAreClosed()
    {
        ProfileRepository profiles(db->connection());
        SessionRepository sessions(db->connection());
        const int profileId = profiles.save(sample());

        sessions.start(profileId);
        sessions.start(profileId);
        QCOMPARE(sessions.closeUnfinished(), 2);
        QCOMPARE(sessions.closeUnfinished(), 0);
    }
};

QTEST_GUILESS_MAIN(TestStorage)
#include "tst_storage.moc"
