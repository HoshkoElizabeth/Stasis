#include "SessionRepository.h"

#include <QSqlQuery>
#include <QVariant>

namespace {
QString toDb(const QDateTime &dt)
{
    return dt.toUTC().toString(Qt::ISODate);
}

QDateTime fromDb(const QVariant &value)
{
    if (value.isNull())
        return {};
    return QDateTime::fromString(value.toString(), Qt::ISODate).toLocalTime();
}
}

SessionRepository::SessionRepository(QSqlDatabase db)
    : m_db(db)
{
}

int SessionRepository::start(int profileId, const QDateTime &at)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO sessions (profile_id, started_at) VALUES (?, ?)");
    query.addBindValue(profileId);
    query.addBindValue(toDb(at));
    if (!query.exec())
        return -1;
    return query.lastInsertId().toInt();
}

bool SessionRepository::finish(int sessionId, const QDateTime &at)
{
    QSqlQuery query(m_db);
    query.prepare("UPDATE sessions SET ended_at = ? WHERE id = ? AND ended_at IS NULL");
    query.addBindValue(toDb(at));
    query.addBindValue(sessionId);
    return query.exec() && query.numRowsAffected() > 0;
}

int SessionRepository::closeUnfinished(const QDateTime &at)
{
    QSqlQuery query(m_db);
    query.prepare("UPDATE sessions SET ended_at = ? WHERE ended_at IS NULL");
    query.addBindValue(toDb(at));
    if (!query.exec())
        return 0;
    return query.numRowsAffected();
}

QList<SessionRecord> SessionRepository::recent(int limit) const
{
    QList<SessionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, profile_id, started_at, ended_at FROM sessions "
                  "ORDER BY id DESC LIMIT ?");
    query.addBindValue(limit);
    query.exec();
    while (query.next()) {
        SessionRecord s;
        s.id = query.value(0).toInt();
        s.profileId = query.value(1).isNull() ? -1 : query.value(1).toInt();
        s.startedAt = fromDb(query.value(2));
        s.endedAt = fromDb(query.value(3));
        result << s;
    }
    return result;
}

qint64 SessionRepository::totalFocusSecs() const
{
    QSqlQuery query(m_db);
    query.exec("SELECT COALESCE(SUM(strftime('%s', ended_at) - strftime('%s', started_at)), 0) "
               "FROM sessions WHERE ended_at IS NOT NULL");
    return query.next() ? query.value(0).toLongLong() : 0;
}
