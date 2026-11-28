#include "ProfileRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

ProfileRepository::ProfileRepository(QSqlDatabase db)
    : m_db(db)
{
}

QList<Profile> ProfileRepository::all() const
{
    QList<Profile> result;
    QSqlQuery query(m_db);
    query.exec("SELECT id, name, icon FROM profiles ORDER BY id");
    while (query.next()) {
        Profile p;
        p.id = query.value(0).toInt();
        p.name = query.value(1).toString();
        p.icon = query.value(2).toString();
        p.blockedDomains = loadList("blocked_domains", "domain", p.id);
        p.frozenProcesses = loadList("frozen_processes", "process_name", p.id);
        result << p;
    }
    return result;
}

std::optional<Profile> ProfileRepository::find(int id) const
{
    const QList<Profile> profiles = all();
    for (const Profile &p : profiles) {
        if (p.id == id)
            return p;
    }
    return std::nullopt;
}

int ProfileRepository::save(const Profile &profile)
{
    m_db.transaction();
    QSqlQuery query(m_db);
    int id = profile.id;

    if (id < 0) {
        query.prepare("INSERT INTO profiles (name, icon) VALUES (?, ?)");
        query.addBindValue(profile.name);
        query.addBindValue(profile.icon);
    } else {
        query.prepare("UPDATE profiles SET name = ?, icon = ? WHERE id = ?");
        query.addBindValue(profile.name);
        query.addBindValue(profile.icon);
        query.addBindValue(id);
    }

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        m_db.rollback();
        return -1;
    }
    if (id < 0)
        id = query.lastInsertId().toInt();

    if (!replaceList("blocked_domains", "domain", id, profile.blockedDomains)
        || !replaceList("frozen_processes", "process_name", id, profile.frozenProcesses)) {
        m_db.rollback();
        return -1;
    }

    m_db.commit();
    return id;
}

bool ProfileRepository::remove(int id)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM profiles WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool ProfileRepository::isEmpty() const
{
    QSqlQuery query(m_db);
    query.exec("SELECT COUNT(*) FROM profiles");
    return !query.next() || query.value(0).toInt() == 0;
}

QStringList ProfileRepository::loadList(const QString &table, const QString &column,
                                        int profileId) const
{
    QStringList values;
    QSqlQuery query(m_db);
    query.prepare(QString("SELECT %1 FROM %2 WHERE profile_id = ? ORDER BY rowid")
                      .arg(column, table));
    query.addBindValue(profileId);
    query.exec();
    while (query.next())
        values << query.value(0).toString();
    return values;
}

bool ProfileRepository::replaceList(const QString &table, const QString &column,
                                    int profileId, const QStringList &values)
{
    QSqlQuery query(m_db);
    query.prepare(QString("DELETE FROM %1 WHERE profile_id = ?").arg(table));
    query.addBindValue(profileId);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    query.prepare(QString("INSERT OR IGNORE INTO %1 (profile_id, %2) VALUES (?, ?)")
                      .arg(table, column));
    for (const QString &raw : values) {
        const QString value = raw.trimmed();
        if (value.isEmpty())
            continue;
        query.addBindValue(profileId);
        query.addBindValue(value);
        if (!query.exec()) {
            m_lastError = query.lastError().text();
            return false;
        }
    }
    return true;
}
