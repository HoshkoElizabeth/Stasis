#include "AppState.h"

#include <QJsonArray>

#include "protocol/Protocol.h"
#include "theme/Theme.h"

AppState::AppState(ServiceClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    connect(m_client, &ServiceClient::connectedChanged, this, [this](bool connected) {
        m_connected = connected;
        if (connected) {
            refreshProfiles();
            refreshStatus();
        } else {
            m_status = {};
            emit statusChanged();
        }
        emit connectionChanged(connected);
    });
    connect(m_client, &ServiceClient::stateChanged, this, [this](const QJsonObject &state) {
        m_status = state;
        emit statusChanged();
    });
}

std::optional<Profile> AppState::profile(int id) const
{
    for (const Profile &p : m_profiles)
        if (p.id == id)
            return p;
    return std::nullopt;
}

QDateTime AppState::startedAt() const
{
    return QDateTime::fromString(m_status.value("startedAt").toString(), Qt::ISODate);
}

QDateTime AppState::endsAt() const
{
    return QDateTime::fromString(m_status.value("endsAt").toString(), Qt::ISODate);
}

void AppState::refreshProfiles()
{
    m_client->send(Protocol::Cmd::ListProfiles, {}, [this](bool ok, const QJsonValue &data, const QString &) {
        if (!ok)
            return;
        m_profiles.clear();
        for (const QJsonValue &v : data.toArray())
            m_profiles << Protocol::profileFromJson(v.toObject());
        emit profilesChanged();
    });
}

void AppState::refreshStatus()
{
    m_client->send(Protocol::Cmd::Status, {}, [this](bool ok, const QJsonValue &data, const QString &) {
        if (!ok)
            return;
        m_status = data.toObject();
        emit statusChanged();
    });
}

void AppState::request(const QString &cmd, const QJsonObject &params,
                       std::function<void(const QJsonValue &)> onOk,
                       std::function<void(const QString &)> onError)
{
    m_client->send(cmd, params, [this, onOk, onError](bool ok, const QJsonValue &data, const QString &error) {
        if (ok) {
            if (onOk)
                onOk(data);
            return;
        }
        const QString text = Theme::humanizeError(error);
        if (onError)
            onError(text);
        else
            emit message(text, true);
    });
}
