#ifndef SERVICECONTROLLER_H
#define SERVICECONTROLLER_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTimer>

#include "ProfileRepository.h"
#include "SessionManager.h"
#include "SessionRepository.h"

class QLocalServer;
class QLocalSocket;

class ServiceController : public QObject
{
    Q_OBJECT

public:
    ServiceController(SessionManager &session, ProfileRepository &profiles,
                      SessionRepository &sessions, QObject *parent = nullptr);
    ~ServiceController() override;

    bool listen(const QString &name);
    QString lastError() const { return m_lastError; }

    // окремо від сокетів, щоб можна було тестувати
    QJsonObject handle(const QJsonObject &request);
    QJsonObject status() const;

    void stopSession();

signals:
    void stateChanged();

private:
    QJsonObject activate(int id, const QJsonObject &params);
    void onNewConnection();
    void onReadyRead(QLocalSocket *socket);
    void broadcastState();

    SessionManager &m_session;
    ProfileRepository &m_profiles;
    SessionRepository &m_sessions;

    QLocalServer *m_server = nullptr;
    QList<QLocalSocket *> m_clients;
    QTimer m_endTimer;
    int m_sessionId = -1;
    QDateTime m_endsAt;
    QString m_lastError;
};

#endif // SERVICECONTROLLER_H
