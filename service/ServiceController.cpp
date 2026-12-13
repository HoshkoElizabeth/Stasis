#include "ServiceController.h"

#include <QJsonArray>
#include <QLocalServer>
#include <QLocalSocket>

#include "protocol/Protocol.h"
#include "stats/UsageStats.h"

namespace {
const int kWatchdogMs = 2000;
const int kScheduleMs = 30000;
}

ServiceController::ServiceController(SessionManager &session, ProfileRepository &profiles,
                                     SessionRepository &sessions, ScheduleRepository &schedules,
                                     QObject *parent)
    : QObject(parent)
    , m_session(session)
    , m_profiles(profiles)
    , m_sessions(sessions)
    , m_schedules(schedules)
{
    m_endTimer.setSingleShot(true);
    m_endTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_endTimer, &QTimer::timeout, this, &ServiceController::endSession);

    m_watchdogTimer.setInterval(kWatchdogMs);
    connect(&m_watchdogTimer, &QTimer::timeout, this, &ServiceController::runWatchdog);
    m_watchdogTimer.start();

    m_scheduleTimer.setInterval(kScheduleMs);
    connect(&m_scheduleTimer, &QTimer::timeout, this, [this] { checkSchedules(); });
    m_scheduleTimer.start();

    connect(this, &ServiceController::stateChanged, this, &ServiceController::broadcastState);
}

ServiceController::~ServiceController()
{
    finishSession();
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

QString ServiceController::recover(const QDateTime &now)
{
    QStringList log;
    bool restored = false;

    for (const SessionRecord &s : m_sessions.unfinished()) {
        const QList<qint64> pids = m_sessions.frozenPids(s.id);

        // строгу сесію продовжуємо, навіть якщо службу вбили чи перезавантажили ПК
        if (!restored && s.strict && s.plannedEnd.isValid() && s.plannedEnd > now) {
            const auto profile = m_profiles.find(s.profileId);
            if (profile && m_session.activate(*profile, s.startedAt, pids)) {
                m_sessionId = s.id;
                m_strict = true;
                m_endsAt = s.plannedEnd;
                m_source = Source::Restored;
                m_endTimer.start(int(now.msecsTo(s.plannedEnd)));
                persistFrozenPids();
                restored = true;
                log << QString("Strict session restored, %1 min left.").arg(strictMinutesLeft());
                continue;
            }
        }

        m_session.releaseProcesses(pids);
        const QDateTime end = s.plannedEnd.isValid() && s.plannedEnd < now ? s.plannedEnd : now;
        m_sessions.finish(s.id, end);
        log << QString("Closed unfinished session #%1, resumed %2 process(es).").arg(s.id).arg(pids.size());
    }

    if (restored)
        emit stateChanged();
    return log.join('\n');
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
        if (const int left = strictMinutesLeft())
            return error(id, QString("Strict mode is on: %1 min left").arg(left));
        endSession();
        return ok(id);
    }

    if (cmd == Cmd::Agenda) {
        const QDate monday = QDate::currentDate().addDays(1 - QDate::currentDate().dayOfWeek());
        QDate from = QDate::fromString(params.value("from").toString(), Qt::ISODate);
        QDate to = QDate::fromString(params.value("to").toString(), Qt::ISODate);
        if (!from.isValid())
            from = monday;
        if (!to.isValid() || to < from || from.daysTo(to) > 62)
            to = from.addDays(6);
        return ok(id, agenda(from, to));
    }

    if (cmd == Cmd::Stats)
        return ok(id, stats(params.value("days").toInt(371)));

    if (cmd == Cmd::ListSchedules) {
        QJsonArray list;
        for (const Schedule &s : m_schedules.all())
            list << toJson(s);
        return ok(id, list);
    }

    if (cmd == Cmd::SaveSchedule) {
        const Schedule s = scheduleFromJson(params.value("schedule").toObject());
        if (!m_profiles.find(s.profileId))
            return error(id, "Profile not found");
        if (!s.isOneTime() && (s.days <= 0 || s.days > 0x7F))
            return error(id, "Choose at least one day or a date");
        if (s.startMinute < 0 || s.startMinute >= 24 * 60 || s.durationMinutes < 1
            || s.durationMinutes > 24 * 60)
            return error(id, "Invalid time");
        const PlannedSession conflict = Planner::findConflict(s, m_schedules.all());
        if (conflict.scheduleId >= 0) {
            const auto other = m_profiles.find(conflict.profileId);
            return error(id, QString("Overlaps with \"%1\" at %2")
                                 .arg(other ? other->name : QString("?"),
                                      conflict.start.toString("dd.MM HH:mm")));
        }
        const int savedId = m_schedules.save(s);
        if (savedId < 0)
            return error(id, "Cannot save schedule: " + m_schedules.lastError());
        return ok(id, savedId);
    }

    if (cmd == Cmd::DeleteSchedule) {
        if (!m_schedules.remove(params.value("id").toInt(-1)))
            return error(id, "Schedule not found");
        return ok(id);
    }

    return error(id, "Unknown command: " + cmd);
}

QJsonObject ServiceController::activate(int id, const QJsonObject &params)
{
    using namespace Protocol;
    if (const int left = strictMinutesLeft())
        return error(id, QString("Strict mode is on: %1 min left").arg(left));

    const auto profile = m_profiles.find(params.value("id").toInt(-1));
    if (!profile)
        return error(id, "Profile not found");

    const int minutes = params.value("minutes").toInt(0);  // 0 = без обмеження
    const bool strict = params.value("strict").toBool(false);
    if (strict && minutes <= 0)
        return error(id, "Strict mode needs a session duration");

    const QString failure = startSession(*profile, minutes, strict, Source::Manual);
    if (!failure.isEmpty())
        return error(id, failure);
    return ok(id, status());
}

QString ServiceController::startSession(const Profile &profile, int minutes, bool strict, Source source)
{
    if (m_session.isActive())
        endSession();

    if (!m_session.activate(profile))
        return m_session.lastError();

    m_strict = strict;
    m_source = source;
    m_endsAt = minutes > 0 ? m_session.startedAt().addSecs(qint64(minutes) * 60) : QDateTime();
    m_sessionId = m_sessions.start(profile.id, m_session.startedAt(), m_endsAt, strict);
    persistFrozenPids();
    if (minutes > 0)
        m_endTimer.start(minutes * 60 * 1000);

    emit stateChanged();
    return {};
}

void ServiceController::finishSession()
{
    // строгу сесію не завершуємо: після перезапуску служба її відновить
    if (strictMinutesLeft() > 0)
        return;
    endSession();
}

void ServiceController::endSession()
{
    m_endTimer.stop();
    const bool wasActive = m_session.isActive();
    if (wasActive) {
        m_session.deactivate();
        if (m_sessionId > 0)
            m_sessions.finish(m_sessionId);
    }
    m_sessionId = -1;
    m_endsAt = QDateTime();
    m_strict = false;
    m_source = Source::Manual;
    if (wasActive)
        emit stateChanged();
}

int ServiceController::strictMinutesLeft() const
{
    if (!m_session.isActive() || !m_strict || !m_endsAt.isValid())
        return 0;
    const qint64 secs = QDateTime::currentDateTime().secsTo(m_endsAt);
    return secs > 0 ? int((secs + 59) / 60) : 0;
}

void ServiceController::runWatchdog()
{
    if (!m_session.isActive())
        return;
    if (m_session.enforce().changed()) {
        persistFrozenPids();
        emit stateChanged();
    }
}

void ServiceController::checkSchedules(const QDateTime &now)
{
    if (m_session.isActive())
        return;

    for (const Schedule &s : m_schedules.all()) {
        const int left = s.minutesLeftAt(now);
        if (left <= 0 || m_scheduleFired.value(s.id) == now.date())
            continue;
        const auto profile = m_profiles.find(s.profileId);
        if (!profile)
            continue;
        m_scheduleFired[s.id] = now.date();
        startSession(*profile, left, s.strict, Source::Schedule);
        return;
    }
}

void ServiceController::persistFrozenPids()
{
    if (m_sessionId > 0)
        m_sessions.setFrozenPids(m_sessionId, m_session.suspendedPids());
}

QJsonArray ServiceController::agenda(const QDate &from, const QDate &to) const
{
    QHash<int, Profile> profiles;
    for (const Profile &p : m_profiles.all())
        profiles.insert(p.id, p);

    QJsonArray list;
    for (const PlannedSession &p : Planner::occurrences(m_schedules.all(), from, to)) {
        const Profile profile = profiles.value(p.profileId);
        list << QJsonObject{
            { "scheduleId", p.scheduleId },
            { "profileId", p.profileId },
            { "profileName", profile.name },
            { "profileIcon", profile.icon },
            { "start", p.start.toString(Qt::ISODate) },
            { "end", p.end.toString(Qt::ISODate) },
            { "strict", p.strict },
            { "oneTime", p.oneTime },
        };
    }
    return list;
}

QJsonObject ServiceController::stats(int dayCount, const QDateTime &now) const
{
    dayCount = qBound(1, dayCount, 3660);
    const QDate today = now.date();
    const UsageStats::DailySecs days = m_sessions.dailyUsage(today.addDays(1 - dayCount), today, now);

    QJsonArray list;
    qint64 weekSecs = 0;
    for (auto it = days.cbegin(); it != days.cend(); ++it) {
        list << QJsonObject{ { "date", it.key().toString(Qt::ISODate) }, { "secs", it.value() } };
        if (it.key() > today.addDays(-7))
            weekSecs += it.value();
    }

    // серії рахуємо за довший період, ніж показуємо
    const UsageStats::DailySecs history = m_sessions.dailyUsage(today.addDays(-3650), today, now);
    return {
        { "days", list },
        { "todaySecs", days.value(today) },
        { "weekSecs", weekSecs },
        { "totalSecs", m_sessions.totalSecs() },
        { "currentStreak", UsageStats::currentStreak(history, today) },
        { "longestStreak", UsageStats::longestStreak(history) },
    };
}

QJsonObject ServiceController::status() const
{
    QJsonObject json{
        { "active", m_session.isActive() },
        { "totalSecs", m_sessions.totalSecs() },
    };
    if (m_session.isActive()) {
        const Profile p = *m_session.activeProfile();
        static const char *sources[] = { "manual", "schedule", "restored" };
        json["profileId"] = p.id;
        json["profileName"] = p.name;
        json["startedAt"] = m_session.startedAt().toString(Qt::ISODate);
        json["endsAt"] = m_endsAt.isValid() ? m_endsAt.toString(Qt::ISODate) : QString();
        json["strict"] = m_strict;
        json["strictMinutesLeft"] = strictMinutesLeft();
        json["source"] = sources[int(m_source)];
        json["blockedCount"] = p.blockedDomains.size();
        json["suspendedCount"] = m_session.suspendedCount();
        json["pausedApps"] = m_session.pausedAppCount();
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
