#include "SessionRepository.h"

#include <QSqlQuery>
#include <QVariant>

namespace {
QVariant toDb(const QDateTime &dt)
{
    return dt.isValid() ? QVariant(dt.toUTC().toString(Qt::ISODate)) : QVariant();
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

int SessionRepository::start(int profileId, const QDateTime &at, const QDateTime &plannedEnd, bool strict)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO sessions (profile_id, started_at, planned_end, strict) VALUES (?, ?, ?, ?)");
    query.addBindValue(profileId);
    query.addBindValue(toDb(at));
    query.addBindValue(toDb(plannedEnd));
    query.addBindValue(strict ? 1 : 0);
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
    if (!query.exec() || query.numRowsAffected() == 0)
        return false;

    query.prepare("DELETE FROM session_processes WHERE session_id = ?");
    query.addBindValue(sessionId);
    query.exec();
    return true;
}

void SessionRepository::setFrozenPids(int sessionId, const QList<qint64> &pids)
{
    m_db.transaction();
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM session_processes WHERE session_id = ?");
    query.addBindValue(sessionId);
    query.exec();

    query.prepare("INSERT OR IGNORE INTO session_processes (session_id, pid) VALUES (?, ?)");
    for (qint64 pid : pids) {
        query.addBindValue(sessionId);
        query.addBindValue(pid);
        query.exec();
    }
    m_db.commit();
}

QList<qint64> SessionRepository::frozenPids(int sessionId) const
{
    QList<qint64> pids;
    QSqlQuery query(m_db);
    query.prepare("SELECT pid FROM session_processes WHERE session_id = ?");
    query.addBindValue(sessionId);
    query.exec();
    while (query.next())
        pids << query.value(0).toLongLong();
    return pids;
}

QList<SessionRecord> SessionRepository::unfinished() const
{
    return select("WHERE ended_at IS NULL", 1000);
}

QList<SessionRecord> SessionRepository::recent(int limit) const
{
    return select(QString(), limit);
}

QList<SessionRecord> SessionRepository::select(const QString &where, int limit) const
{
    QList<SessionRecord> result;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, profile_id, started_at, ended_at, planned_end, strict FROM sessions "
                  + where + " ORDER BY id DESC LIMIT ?");
    query.addBindValue(limit);
    query.exec();
    while (query.next()) {
        SessionRecord s;
        s.id = query.value(0).toInt();
        s.profileId = query.value(1).isNull() ? -1 : query.value(1).toInt();
        s.startedAt = fromDb(query.value(2));
        s.endedAt = fromDb(query.value(3));
        s.plannedEnd = fromDb(query.value(4));
        s.strict = query.value(5).toInt() != 0;
        result << s;
    }
    return result;
}

UsageStats::DailySecs SessionRepository::dailyUsage(const QDate &from, const QDate &to,
                                                    const QDateTime &now) const
{
    const QDateTime rangeStart(from, QTime(0, 0));
    const QDateTime rangeEnd(to.addDays(1), QTime(0, 0));

    QSqlQuery query(m_db);
    query.prepare("SELECT started_at, ended_at FROM sessions WHERE started_at < ? "
                  "AND (ended_at IS NULL OR ended_at > ?)");
    query.addBindValue(toDb(rangeEnd));
    query.addBindValue(toDb(rangeStart));
    query.exec();

    QList<UsageStats::Interval> intervals;
    while (query.next()) {
        const QDateTime start = qMax(fromDb(query.value(0)), rangeStart);
        const QDateTime end = qMin(query.value(1).isNull() ? now : fromDb(query.value(1)), rangeEnd);
        if (start < end)
            intervals << UsageStats::Interval{ start, end };
    }
    return UsageStats::splitByDay(intervals);
}

qint64 SessionRepository::totalSecs() const
{
    QSqlQuery query(m_db);
    query.exec("SELECT COALESCE(SUM(strftime('%s', ended_at) - strftime('%s', started_at)), 0) "
               "FROM sessions WHERE ended_at IS NOT NULL");
    return query.next() ? query.value(0).toLongLong() : 0;
}
