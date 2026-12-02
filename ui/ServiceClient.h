#ifndef SERVICECLIENT_H
#define SERVICECLIENT_H

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QTimer>
#include <functional>

class QLocalSocket;

class ServiceClient : public QObject
{
    Q_OBJECT

public:
    using Callback = std::function<void(bool ok, const QJsonValue &data, const QString &error)>;

    explicit ServiceClient(const QString &serverName, QObject *parent = nullptr);

    void start();
    bool isConnected() const;
    void send(const QString &cmd, const QJsonObject &params = {}, Callback callback = {});

signals:
    void connectedChanged(bool connected);
    void stateChanged(const QJsonObject &state);

private:
    void onReadyRead();

    QString m_serverName;
    QLocalSocket *m_socket;
    QTimer m_reconnectTimer;
    QByteArray m_buffer;
    QHash<int, Callback> m_pending;
    int m_nextId = 1;
};

#endif // SERVICECLIENT_H
