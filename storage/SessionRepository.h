#ifndef SESSIONREPOSITORY_H
#define SESSIONREPOSITORY_H

#include <QList>
#include <QSqlDatabase>

#include "model/SessionRecord.h"

class SessionRepository
{
public:
    explicit SessionRepository(QSqlDatabase db);

    int start(int profileId, const QDateTime &at = QDateTime::currentDateTime());
    bool finish(int sessionId, const QDateTime &at = QDateTime::currentDateTime());

    // сесії, що лишились відкритими після збою
    int closeUnfinished(const QDateTime &at = QDateTime::currentDateTime());

    QList<SessionRecord> recent(int limit = 20) const;
    qint64 totalFocusSecs() const;

private:
    QSqlDatabase m_db;
};

#endif // SESSIONREPOSITORY_H
