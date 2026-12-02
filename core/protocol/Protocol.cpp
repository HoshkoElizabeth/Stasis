#include "Protocol.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace Protocol {

QJsonObject toJson(const Profile &profile)
{
    return {
        { "id", profile.id },
        { "name", profile.name },
        { "icon", profile.icon },
        { "blockedDomains", QJsonArray::fromStringList(profile.blockedDomains) },
        { "frozenProcesses", QJsonArray::fromStringList(profile.frozenProcesses) },
    };
}

static QStringList toStringList(const QJsonValue &value)
{
    QStringList result;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &item : array)
        result << item.toString();
    return result;
}

Profile profileFromJson(const QJsonObject &json)
{
    Profile p;
    p.id = json.value("id").toInt(-1);
    p.name = json.value("name").toString();
    p.icon = json.value("icon").toString();
    p.blockedDomains = toStringList(json.value("blockedDomains"));
    p.frozenProcesses = toStringList(json.value("frozenProcesses"));
    return p;
}

QJsonObject toJson(const Schedule &s)
{
    return {
        { "id", s.id },
        { "profileId", s.profileId },
        { "days", s.days },
        { "startMinute", s.startMinute },
        { "durationMinutes", s.durationMinutes },
        { "strict", s.strict },
        { "enabled", s.enabled },
        { "date", s.isOneTime() ? s.date.toString(Qt::ISODate) : QString() },
    };
}

Schedule scheduleFromJson(const QJsonObject &json)
{
    Schedule s;
    s.id = json.value("id").toInt(-1);
    s.profileId = json.value("profileId").toInt(-1);
    s.days = json.value("days").toInt(0);
    s.startMinute = json.value("startMinute").toInt(0);
    s.durationMinutes = json.value("durationMinutes").toInt(60);
    s.strict = json.value("strict").toBool(false);
    s.enabled = json.value("enabled").toBool(true);
    s.date = QDate::fromString(json.value("date").toString(), Qt::ISODate);
    return s;
}

QByteArray encode(const QJsonObject &message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

QList<QJsonObject> takeMessages(QByteArray &buffer)
{
    QList<QJsonObject> messages;
    int newline;
    while ((newline = buffer.indexOf('\n')) >= 0) {
        const QByteArray line = buffer.left(newline);
        buffer.remove(0, newline + 1);
        const QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isObject())
            messages << doc.object();
    }
    return messages;
}

QJsonObject ok(int id, const QJsonValue &data)
{
    return { { "id", id }, { "ok", true }, { "data", data } };
}

QJsonObject error(int id, const QString &message)
{
    return { { "id", id }, { "ok", false }, { "error", message } };
}

} // namespace Protocol
