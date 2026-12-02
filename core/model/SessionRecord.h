#ifndef SESSIONRECORD_H
#define SESSIONRECORD_H

#include <QDateTime>

struct SessionRecord
{
    int id = -1;
    int profileId = -1;
    QDateTime startedAt;
    QDateTime endedAt;      // невалідний, поки сесія триває
    QDateTime plannedEnd;   // невалідний, якщо без обмеження часу
    bool strict = false;

    bool isFinished() const { return endedAt.isValid(); }
    qint64 durationSecs() const { return isFinished() ? startedAt.secsTo(endedAt) : 0; }
};

#endif // SESSIONRECORD_H
