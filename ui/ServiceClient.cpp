#include "ServiceClient.h"

#include <QLocalSocket>

#include "protocol/Protocol.h"

ServiceClient::ServiceClient(const QString &serverName, QObject *parent)
    : QObject(parent)
    , m_serverName(serverName)
    , m_socket(new QLocalSocket(this))
{
    m_reconnectTimer.setInterval(2000);
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this] {
        if (m_socket->state() == QLocalSocket::UnconnectedState)
            m_socket->connectToServer(m_serverName);
    });

    connect(m_socket, &QLocalSocket::connected, this, [this] {
        m_reconnectTimer.stop();
        emit connectedChanged(true);
    });
    connect(m_socket, &QLocalSocket::disconnected, this, [this] {
        // відповіді вже не прийдуть
        const auto pending = m_pending;
        m_pending.clear();
        for (const Callback &cb : pending)
            if (cb)
                cb(false, {}, tr("The service stopped"));
        m_buffer.clear();
        emit connectedChanged(false);
        m_reconnectTimer.start();
    });
    connect(m_socket, &QLocalSocket::readyRead, this, &ServiceClient::onReadyRead);
}

void ServiceClient::start()
{
    m_socket->connectToServer(m_serverName);
    m_reconnectTimer.start();
}

bool ServiceClient::isConnected() const
{
    return m_socket->state() == QLocalSocket::ConnectedState;
}

void ServiceClient::send(const QString &cmd, const QJsonObject &params, Callback callback)
{
    if (!isConnected()) {
        if (callback)
            callback(false, {}, tr("The service is not running"));
        return;
    }
    const int id = m_nextId++;
    if (callback)
        m_pending.insert(id, callback);
    m_socket->write(Protocol::encode({ { "id", id }, { "cmd", cmd }, { "params", params } }));
}

void ServiceClient::onReadyRead()
{
    m_buffer += m_socket->readAll();
    const QList<QJsonObject> messages = Protocol::takeMessages(m_buffer);
    for (const QJsonObject &message : messages) {
        if (message.value("event").toString() == Protocol::kStateEvent) {
            emit stateChanged(message.value("data").toObject());
            continue;
        }
        const Callback callback = m_pending.take(message.value("id").toInt());
        if (callback)
            callback(message.value("ok").toBool(), message.value("data"),
                     message.value("error").toString());
    }
}
