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
    return true;
}
