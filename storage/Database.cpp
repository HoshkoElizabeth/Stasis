#include "Database.h"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

Database::Database(const QString &path, const QString &connectionName)
    : m_path(path)
    , m_connectionName(connectionName)
{
}

Database::~Database()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString Database::defaultPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/stasis.db";
}

bool Database::open()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    db.setDatabaseName(m_path);
    if (!db.open()) {
        m_lastError = db.lastError().text();
        return false;
    }
    return createSchema();
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(m_connectionName);
}

bool Database::createSchema()
{
    const QStringList statements = {
        "PRAGMA foreign_keys = ON",
        "CREATE TABLE IF NOT EXISTS profiles ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT NOT NULL UNIQUE,"
        "  icon TEXT NOT NULL DEFAULT '')",
        "CREATE TABLE IF NOT EXISTS blocked_domains ("
        "  profile_id INTEGER NOT NULL REFERENCES profiles(id) ON DELETE CASCADE,"
        "  domain TEXT NOT NULL,"
        "  PRIMARY KEY (profile_id, domain))",
        "CREATE TABLE IF NOT EXISTS frozen_processes ("
        "  profile_id INTEGER NOT NULL REFERENCES profiles(id) ON DELETE CASCADE,"
        "  process_name TEXT NOT NULL,"
        "  PRIMARY KEY (profile_id, process_name))",
        "CREATE TABLE IF NOT EXISTS sessions ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  profile_id INTEGER REFERENCES profiles(id) ON DELETE SET NULL,"
        "  started_at TEXT NOT NULL,"
        "  ended_at TEXT)",
    };

    QSqlQuery query(connection());
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            m_lastError = query.lastError().text();
            return false;
        }
    }
    return migrate();
}

// версія схеми в PRAGMA user_version; старі бази оновлюються без втрати даних
bool Database::migrate()
{
    QSqlQuery query(connection());
    query.exec("PRAGMA user_version");
    const int version = query.next() ? query.value(0).toInt() : 0;

    if (version < 1) {
        const QStringList v1 = {
            "ALTER TABLE sessions ADD COLUMN planned_end TEXT",
            "ALTER TABLE sessions ADD COLUMN strict INTEGER NOT NULL DEFAULT 0",
            "CREATE TABLE session_processes ("
            "  session_id INTEGER NOT NULL REFERENCES sessions(id) ON DELETE CASCADE,"
            "  pid INTEGER NOT NULL,"
            "  PRIMARY KEY (session_id, pid))",
            "CREATE TABLE schedules ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  profile_id INTEGER NOT NULL REFERENCES profiles(id) ON DELETE CASCADE,"
            "  days INTEGER NOT NULL,"
            "  start_minute INTEGER NOT NULL,"
            "  duration_minutes INTEGER NOT NULL,"
            "  strict INTEGER NOT NULL DEFAULT 0,"
            "  enabled INTEGER NOT NULL DEFAULT 1)",
            "PRAGMA user_version = 1",
        };
        connection().transaction();
        for (const QString &sql : v1) {
            if (!query.exec(sql)) {
                m_lastError = "Migration to v1 failed: " + query.lastError().text();
                connection().rollback();
                return false;
            }
        }
        connection().commit();
    }

    if (version < 2) {
        if (!query.exec("ALTER TABLE schedules ADD COLUMN date TEXT")
            || !query.exec("PRAGMA user_version = 2")) {
            m_lastError = "Migration to v2 failed: " + query.lastError().text();
            return false;
        }
    }
    return true;
}
