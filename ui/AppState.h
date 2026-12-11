#ifndef APPSTATE_H
#define APPSTATE_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <optional>

#include "ServiceClient.h"
#include "model/Profile.h"

// спільний стан UI: зв'язок зі службою, середовища, поточна сесія
class AppState : public QObject
{
    Q_OBJECT

public:
    explicit AppState(ServiceClient *client, QObject *parent = nullptr);

    ServiceClient *client() const { return m_client; }
    bool isConnected() const { return m_connected; }

    const QList<Profile> &profiles() const { return m_profiles; }
    std::optional<Profile> profile(int id) const;

    const QJsonObject &status() const { return m_status; }
    bool isActive() const { return m_status.value("active").toBool(); }
    int activeProfileId() const { return isActive() ? m_status.value("profileId").toInt(-1) : -1; }
    QDateTime startedAt() const;
    QDateTime endsAt() const;  // невалідний — без обмеження
    bool isStrict() const { return isActive() && m_status.value("strict").toBool(); }

    void refreshProfiles();
    void refreshStatus();

    // відповідь служби з помилкою → повідомлення; повертає ok
    void request(const QString &cmd, const QJsonObject &params,
                 std::function<void(const QJsonValue &data)> onOk = {},
                 std::function<void(const QString &error)> onError = {});

    void notify(const QString &text, bool error = false) { emit message(text, error); }
    void schedulesEdited() { emit schedulesChanged(); }

signals:
    void connectionChanged(bool connected);
    void profilesChanged();
    void statusChanged();
    void schedulesChanged();
    void message(const QString &text, bool error);

private:
    ServiceClient *m_client;
    bool m_connected = false;
    QList<Profile> m_profiles;
    QJsonObject m_status;
};

#endif // APPSTATE_H
