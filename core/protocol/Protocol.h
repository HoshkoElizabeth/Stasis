#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include "model/Profile.h"

// обмін між UI і службою: один JSON-об'єкт на рядок
namespace Protocol {

inline const QString kServerName = QStringLiteral("stasis-service");

namespace Cmd {
inline const QString Ping = QStringLiteral("ping");
inline const QString ListProfiles = QStringLiteral("listProfiles");
inline const QString SaveProfile = QStringLiteral("saveProfile");
inline const QString DeleteProfile = QStringLiteral("deleteProfile");
inline const QString Activate = QStringLiteral("activate");
inline const QString Stop = QStringLiteral("stop");
inline const QString Status = QStringLiteral("status");
}

inline const QString kStateEvent = QStringLiteral("state");

QJsonObject toJson(const Profile &profile);
Profile profileFromJson(const QJsonObject &json);

QByteArray encode(const QJsonObject &message);

// виймає з буфера всі повні рядки
QList<QJsonObject> takeMessages(QByteArray &buffer);

QJsonObject ok(int id, const QJsonValue &data = QJsonValue());
QJsonObject error(int id, const QString &message);

} // namespace Protocol

#endif // PROTOCOL_H
