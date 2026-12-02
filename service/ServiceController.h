#ifndef SERVICECONTROLLER_H
#define SERVICECONTROLLER_H

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTimer>

#include "ProfileRepository.h"
#include "ScheduleRepository.h"
#include "SessionManager.h"
#include "SessionRepository.h"

class QLocalServer;
class QLocalSocket;

class ServiceController : public QObject
{
    Q_OBJECT

public:
    ServiceController(SessionManager &session, ProfileRepository &profiles,
                      SessionRepository &sessions, ScheduleRepository &schedules,
                      QObject *parent = nullptr);
    ~ServiceController() override;

    bool listen(const QString &name);
    QString lastError() const { return m_lastError; }

    // відновлення після збою; повертає опис для журналу
    QString recover(const QDateTime &now = QDateTime::currentDateTime());

    // окремо від сокетів і таймерів, щоб можна було тестувати
    QJsonObject handle(const QJsonObject &request);
    QJsonObject status() const;
    QJsonArray agenda(const QDate &from, const QDate &to) const;
    QJsonObject stats(int dayCount, const QDateTime &now = QDateTime::currentDateTime()) const;
    void runWatchdog();
    void checkSchedules(const QDateTime &now = QDateTime::currentDateTime());

    // коли час вийшов або служба зупиняється
    void finishSession();

signals:
    void stateChanged();

private:
    enum class Source { Manual, Schedule, Restored };

    QJsonObject activate(int id, const QJsonObject &params);
    QString startSession(const Profile &profile, int minutes, bool strict, Source source);
    void endSession();
    int strictMinutesLeft() const;
    void persistFrozenPids();

    void onNewConnection();
    void onReadyRead(QLocalSocket *socket);
    void broadcastState();

    SessionManager &m_session;
    ProfileRepository &m_profiles;
    SessionRepository &m_sessions;
    ScheduleRepository &m_schedules;

    QLocalServer *m_server = nullptr;
    QList<QLocalSocket *> m_clients;
    QTimer m_endTimer;
    QTimer m_watchdogTimer;
    QTimer m_scheduleTimer;

    int m_sessionId = -1;
    QDateTime m_endsAt;
    bool m_strict = false;
    Source m_source = Source::Manual;
    QHash<int, QDate> m_scheduleFired;  // щоб після ручної зупинки розклад не вмикав знову
    QString m_lastError;
};

#endif // SERVICECONTROLLER_H
