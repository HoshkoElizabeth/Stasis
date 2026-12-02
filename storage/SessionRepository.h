#ifndef SESSIONREPOSITORY_H
#define SESSIONREPOSITORY_H

#include <QList>
#include <QSqlDatabase>

#include "model/SessionRecord.h"
#include "stats/UsageStats.h"

class SessionRepository
{
public:
    explicit SessionRepository(QSqlDatabase db);

    int start(int profileId, const QDateTime &at = QDateTime::currentDateTime(),
              const QDateTime &plannedEnd = {}, bool strict = false);
    bool finish(int sessionId, const QDateTime &at = QDateTime::currentDateTime());

    // PID заморожених процесів, щоб розморозити їх після збою служби
    void setFrozenPids(int sessionId, const QList<qint64> &pids);
    QList<qint64> frozenPids(int sessionId) const;

    QList<SessionRecord> unfinished() const;
    QList<SessionRecord> recent(int limit = 20) const;
    qint64 totalSecs() const;

    // секунди в середовищах по днях за [from, to]; активну сесію рахуємо до now
    UsageStats::DailySecs dailyUsage(const QDate &from, const QDate &to,
                                     const QDateTime &now = QDateTime::currentDateTime()) const;

private:
    QList<SessionRecord> select(const QString &where, int limit) const;

    QSqlDatabase m_db;
};

#endif // SESSIONREPOSITORY_H
