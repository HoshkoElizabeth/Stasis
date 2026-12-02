#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include "Database.h"
#include "ProfileRepository.h"
#include "ScheduleRepository.h"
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

        QCOMPARE(sessions.totalSecs(), qint64(25 * 60));
        const auto list = sessions.recent();
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.first().durationSecs(), qint64(25 * 60));
    }

    void unfinishedSessionKeepsFrozenPids()
    {
        ProfileRepository profiles(db->connection());
        SessionRepository sessions(db->connection());
        const int profileId = profiles.save(sample());
        const QDateTime start = QDateTime::currentDateTime();

        const int id = sessions.start(profileId, start, start.addSecs(1800), true);
        sessions.setFrozenPids(id, { 101, 102 });

        const auto open = sessions.unfinished();
        QCOMPARE(open.size(), 1);
        QVERIFY(open.first().strict);
        QVERIFY(open.first().plannedEnd.isValid());
        QCOMPARE(sessions.frozenPids(id).size(), 2);

        QVERIFY(sessions.finish(id));
        QVERIFY(sessions.unfinished().isEmpty());
        QVERIFY(sessions.frozenPids(id).isEmpty());
    }

    void schedulesAreStored()
    {
        ProfileRepository profiles(db->connection());
        ScheduleRepository schedules(db->connection());
        Schedule s;
        s.profileId = profiles.save(sample());
        s.days = 0b0011111;
        s.startMinute = 9 * 60;
        s.durationMinutes = 120;
        s.strict = true;
        QVERIFY(schedules.save(s) > 0);

        const auto all = schedules.all();
        QCOMPARE(all.size(), 1);
        QCOMPARE(all.first().startMinute, 9 * 60);
        QVERIFY(all.first().strict);

        QVERIFY(profiles.remove(s.profileId));
        QVERIFY(schedules.all().isEmpty());  // каскадне видалення
    }

    void oldDatabaseIsMigrated()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("old.db");
        {
            QSqlDatabase old = QSqlDatabase::addDatabase("QSQLITE", "old");
            old.setDatabaseName(path);
            QVERIFY(old.open());
            QSqlQuery q(old);
            QVERIFY(q.exec("CREATE TABLE profiles (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "name TEXT NOT NULL UNIQUE, icon TEXT NOT NULL DEFAULT '')"));
            QVERIFY(q.exec("CREATE TABLE sessions (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "profile_id INTEGER, started_at TEXT NOT NULL, ended_at TEXT)"));
            QVERIFY(q.exec("INSERT INTO profiles (name) VALUES ('Old')"));
            old.close();
        }
        QSqlDatabase::removeDatabase("old");

        Database migrated(path, "migrated");
        QVERIFY2(migrated.open(), qPrintable(migrated.lastError()));
        QSqlQuery q(migrated.connection());
        q.exec("PRAGMA user_version");
        QVERIFY(q.next());
        QCOMPARE(q.value(0).toInt(), Database::kSchemaVersion);
        QCOMPARE(ProfileRepository(migrated.connection()).all().size(), 1);
        QVERIFY(SessionRepository(migrated.connection()).start(1) > 0);
    }
};

QTEST_GUILESS_MAIN(TestStorage)
#include "tst_storage.moc"
