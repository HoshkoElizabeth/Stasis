#include "ServiceController.h"

#include <QJsonArray>
#include <QLocalServer>
#include <QLocalSocket>

#include "protocol/Protocol.h"

ServiceController::ServiceController(SessionManager &session, ProfileRepository &profiles,
                                     SessionRepository &sessions, QObject *parent)
    : QObject(parent)
    , m_session(session)
    , m_profiles(profiles)
    , m_sessions(sessions)
{
    m_endTimer.setSingleShot(true);
    connect(&m_endTimer, &QTimer::timeout, this, &ServiceController::stopSession);
    connect(this, &ServiceController::stateChanged, this, &ServiceController::broadcastState);
}

ServiceController::~ServiceController()
{
    stopSession();
}

bool ServiceController::listen(const QString &name)
{
    QLocalServer::removeServer(name);  // старий сокет після збою (Linux)
    m_server = new QLocalServer(this);
    // UI працює без прав адміністратора, тому доступ має бути для всіх
    m_server->setSocketOptions(QLocalServer::WorldAccessOption);
    if (!m_server->listen(name)) {
        m_lastError = m_server->errorString();
        return false;
    }
    connect(m_server, &QLocalServer::newConnection, this, &ServiceController::onNewConnection);
    return true;
}

QJsonObject ServiceController::handle(const QJsonObject &request)
{
    using namespace Protocol;
    const int id = request.value("id").toInt();
    const QString cmd = request.value("cmd").toString();
    const QJsonObject params = request.value("params").toObject();

    if (cmd == Cmd::Ping)
        return ok(id, "pong");

    if (cmd == Cmd::Status)
        return ok(id, status());

    if (cmd == Cmd::ListProfiles) {
        QJsonArray list;
        for (const Profile &p : m_profiles.all())
            list << toJson(p);
        return ok(id, list);
    }

    if (cmd == Cmd::SaveProfile) {
        const Profile profile = profileFromJson(params.value("profile").toObject());
        if (profile.name.trimmed().isEmpty())
            return error(id, "Profile name is empty");
        if (m_session.isActive() && m_session.activeProfile()->id == profile.id)
            return error(id, "Stop the session before editing the active profile");
        const int savedId = m_profiles.save(profile);
        if (savedId < 0)
            return error(id, "Cannot save profile: " + m_profiles.lastError());
        return ok(id, savedId);
    }

    if (cmd == Cmd::DeleteProfile) {
        const int profileId = params.value("id").toInt(-1);
        if (m_session.isActive() && m_session.activeProfile()->id == profileId)
            return error(id, "Stop the session before deleting the active profile");
        if (!m_profiles.remove(profileId))
            return error(id, "Profile not found");
        return ok(id);
    }

    if (cmd == Cmd::Activate)
        return activate(id, params);

    if (cmd == Cmd::Stop) {
        stopSession();
        return ok(id);
    }

    return error(id, "Unknown command: " + cmd);
}

QJsonObject ServiceController::activate(int id, const QJsonObject &params)
{
    using namespace Protocol;
    const auto profile = m_profiles.find(params.value("id").toInt(-1));
    if (!profile)
        return error(id, "Profile not found");

    if (m_session.isActive())
        stopSession();

    if (!m_session.activate(*profile))
        return error(id, m_session.lastError());

    m_sessionId = m_sessions.start(profile->id);

    const int minutes = params.value("minutes").toInt(0);  // 0 = без обмеження
    if (minutes > 0) {
        m_endsAt = QDateTime::currentDateTime().addSecs(minutes * 60);
        m_endTimer.start(minutes * 60 * 1000);
    }

    emit stateChanged();
    return ok(id, status());
}

void ServiceController::stopSession()
{
    m_endTimer.stop();
    m_endsAt = QDateTime();
    if (!m_session.isActive())
        return;

    m_session.deactivate();
    if (m_sessionId > 0)
        m_sessions.finish(m_sessionId);
    m_sessionId = -1;
    emit stateChanged();
}

QJsonObject ServiceController::status() const
{
    QJsonObject json{
        { "active", m_session.isActive() },
        { "totalFocusSecs", m_sessions.totalFocusSecs() },
    };
    if (m_session.isActive()) {
        const Profile p = *m_session.activeProfile();
        json["profileId"] = p.id;
        json["profileName"] = p.name;
        json["startedAt"] = m_session.startedAt().toString(Qt::ISODate);
        json["endsAt"] = m_endsAt.isValid() ? m_endsAt.toString(Qt::ISODate) : QString();
        json["blockedCount"] = p.blockedDomains.size();
        json["suspendedCount"] = m_session.suspendedCount();
    }
    return json;
}

void ServiceController::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        m_clients << socket;
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            m_clients.removeAll(socket);
            socket->deleteLater();
        });
    }
}

void ServiceController::onReadyRead(QLocalSocket *socket)
{
    QByteArray buffer = socket->property("buffer").toByteArray() + socket->readAll();
    const QList<QJsonObject> requests = Protocol::takeMessages(buffer);
    socket->setProperty("buffer", buffer);

    for (const QJsonObject &request : requests)
        socket->write(Protocol::encode(handle(request)));
}

void ServiceController::broadcastState()
{
    const QByteArray message =
        Protocol::encode({ { "event", Protocol::kStateEvent }, { "data", status() } });
    for (QLocalSocket *client : std::as_const(m_clients))
        client->write(message);
}
