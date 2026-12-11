#include "SchedulePage.h"

#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "AppState.h"
#include "pages/ScheduleDialog.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/Elements.h"
#include "widgets/WeekPlanner.h"

using namespace Theme;

namespace {

QDate mondayOf(const QDate &date)
{
    return date.addDays(1 - date.dayOfWeek());
}

QString weekTitle(const QDate &monday)
{
    const QDate sunday = monday.addDays(6);
    const QLocale l;
    const QString range = monday.month() == sunday.month()
                              ? QString("%1 – %2").arg(l.toString(monday, "MMMM d")).arg(sunday.day())
                              : QString("%1 – %2").arg(l.toString(monday, "MMM d"), l.toString(sunday, "MMM d"));
    const QDate thisMonday = mondayOf(QDate::currentDate());
    if (monday == thisMonday)
        return "This week · " + range;
    if (monday == thisMonday.addDays(7))
        return "Next week · " + range;
    if (monday == thisMonday.addDays(-7))
        return "Last week · " + range;
    return range;
}

// «Weekdays», «Mon, Wed, Fri», «Once · Sat, Dec 12»
QString whenText(const Schedule &s)
{
    if (s.isOneTime())
        return "Once · " + QLocale().toString(s.date, "ddd, MMM d");
    static const char *names[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
    switch (s.days) {
    case 0x7F: return "Every day";
    case 0x1F: return "Weekdays";
    case 0x60: return "Weekends";
    default: break;
    }
    // суцільний відрізок днів: «Mon–Thu»
    int first = -1, last = -1, count = 0;
    for (int d = 0; d < 7; ++d)
        if (s.days & (1 << d)) {
            if (first < 0)
                first = d;
            last = d;
            ++count;
        }
    if (count >= 3 && last - first + 1 == count)
        return QString("%1–%2").arg(QString::fromLatin1(names[first]), QString::fromLatin1(names[last]));
    QStringList parts;
    for (int d = 0; d < 7; ++d)
        if (s.days & (1 << d))
            parts << QString::fromLatin1(names[d]);
    return parts.join(", ");
}

QString timeText(const Schedule &s)
{
    const QTime start = QTime(0, 0).addSecs(s.startMinute * 60);
    const QTime end = start.addSecs(s.durationMinutes * 60);
    return QString("%1 – %2").arg(start.toString("HH:mm"), end.toString("HH:mm"));
}

// рядок правила: колір середовища, назва, коли, перемикач
class RuleRow : public QWidget
{
public:
    RuleRow(const Schedule &s, const QString &name, std::function<void()> onOpen, std::function<void(bool)> onToggle,
            QWidget *parent)
        : QWidget(parent)
        , m_schedule(s)
        , m_name(name)
        , m_onOpen(std::move(onOpen))
    {
        setFixedHeight(68);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        m_toggle = new Toggle({}, this);
        m_toggle->setChecked(s.enabled);
        m_toggle->setToolTip(s.enabled ? "Turn off" : "Turn on");
        QObject::connect(m_toggle, &Toggle::toggled, this, [onToggle](bool on) { onToggle(on); });
    }

protected:
    void resizeEvent(QResizeEvent *) override
    {
        const QSize t = m_toggle->sizeHint();
        m_toggle->setGeometry(width() - 46, (height() - t.height()) / 2, 44, t.height());
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->position().x() < width() - 56)
            m_onOpen();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool on = m_schedule.enabled;
        if (underMouse()) {
            p.setPen(Qt::NoPen);
            p.setBrush(withAlpha(Color::text, 6));
            p.drawRoundedRect(QRectF(rect()).adjusted(-8, 3, 0, -3), 10, 10);
        }
        const QColor c = profileColor(m_schedule.profileId);
        p.setPen(Qt::NoPen);
        p.setBrush(on ? c : withAlpha(c, 70));
        p.drawEllipse(QPointF(6, 24), 4, 4);

        const int textW = width() - 80;
        p.setFont(display(13, QFont::Medium));
        p.setPen(on ? Color::text : Color::faint);
        p.drawText(QRect(22, 12, textW, 22), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(m_name, Qt::ElideRight, textW));

        QString when = whenText(m_schedule) + "  ·  " + timeText(m_schedule);
        p.setFont(sans(13));
        p.setPen(on ? Color::muted : Color::faint);
        int x = 22;
        if (m_schedule.strict) {
            // маленький замок
            const QPointF lc(x + 5, 46);
            p.setPen(QPen(on ? Color::accent : Color::faint, 1.3, Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(lc.x() - 3, lc.y() - 8, 6, 7), 0, 180 * 16);
            p.setPen(Qt::NoPen);
            p.setBrush(on ? Color::accent : Color::faint);
            p.drawRoundedRect(QRectF(lc.x() - 4.5, lc.y() - 3.5, 9, 7), 1.5, 1.5);
            x += 16;
            p.setPen(on ? Color::muted : Color::faint);
        }
        p.drawText(QRect(x, 36, textW - (x - 22), 20), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(when, Qt::ElideRight, textW - (x - 22)));

    }

private:
    Schedule m_schedule;
    QString m_name;
    std::function<void()> m_onOpen;
    Toggle *m_toggle;
};

} // namespace

SchedulePage::SchedulePage(AppState *state, QWidget *parent)
    : Spread(3, "Schedule", parent)
    , m_state(state)
{
    setStretch(5, 9);

    // ліва колонка: тиждень і правила
    m_header = new PageHeader(3, "Schedule", {}, this);
    left()->addWidget(m_header);
    left()->addSpacing(16);
    left()->addWidget(new DropCap("Drag on the calendar to add a session, click one to edit it.", this));
    left()->addSpacing(16);

    auto *nav = new QHBoxLayout;
    nav->setSpacing(2);
    auto *prev = makeButton(QString::fromUtf8("‹"), "quiet", this);
    auto *today = makeButton("Today", "quiet", this);
    auto *next = makeButton(QString::fromUtf8("›"), "quiet", this);
    for (QPushButton *b : { prev, next }) {
        b->setFont(display(16));
        b->setFixedSize(34, 34);
    }
    prev->setToolTip("Previous week");
    next->setToolTip("Next week");
    auto *add = makeButton("+  Plan", "primary", this);
    nav->addWidget(prev);
    nav->addWidget(today);
    nav->addWidget(next);
    nav->addStretch();
    nav->addWidget(add);
    left()->addLayout(nav);
    left()->addSpacing(26);

    auto *rulesHead = new QHBoxLayout;
    rulesHead->addWidget(label("Rules", sans(14, QFont::Medium), Color::text, this));
    rulesHead->addStretch();
    m_rulesCount = label({}, mono(11), Color::faint, this);
    rulesHead->addWidget(m_rulesCount);
    left()->addLayout(rulesHead);
    left()->addSpacing(4);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *host = new QWidget(scroll);
    m_rules = new QVBoxLayout(host);
    m_rules->setContentsMargins(8, 0, 6, 0);
    m_rules->setSpacing(0);
    m_rules->addStretch();
    scroll->setWidget(host);
    left()->addWidget(scroll, 1);

    // права колонка: календар на всю висоту
    auto *planScroll = new QScrollArea(this);
    planScroll->setWidgetResizable(true);
    planScroll->setFrameShape(QFrame::NoFrame);
    planScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_planner = new WeekPlanner(planScroll);
    planScroll->setWidget(m_planner);
    right()->addWidget(planScroll, 1);

    connect(prev, &QPushButton::clicked, this, [this] { setWeek(m_monday.addDays(-7)); });
    connect(next, &QPushButton::clicked, this, [this] { setWeek(m_monday.addDays(7)); });
    connect(today, &QPushButton::clicked, this, [this] { setWeek(mondayOf(QDate::currentDate())); });
    connect(add, &QPushButton::clicked, this, [this] {
        Schedule s;
        s.days = 0x1F;  // будні
        s.startMinute = 9 * 60;
        s.durationMinutes = 90;
        edit(s);
    });
    connect(m_planner, &WeekPlanner::entryClicked, this, [this](int id) {
        if (m_schedules.contains(id))
            edit(m_schedules.value(id));
    });
    connect(m_planner, &WeekPlanner::createRequested, this, [this](const QDate &day, int start, int duration) {
        Schedule s;
        s.days = 1 << (day.dayOfWeek() - 1);
        s.startMinute = start;
        s.durationMinutes = duration;
        edit(s, day);
    });
    connect(m_state, &AppState::schedulesChanged, this, &SchedulePage::reload);
    connect(m_state, &AppState::profilesChanged, this, &SchedulePage::reload);
    connect(m_state, &AppState::connectionChanged, this, [this](bool c) {
        if (c)
            reload();
    });

    setWeek(mondayOf(QDate::currentDate()));
}

void SchedulePage::setWeek(const QDate &monday)
{
    m_monday = monday;
    m_header->setSubtitle(weekTitle(monday));
    m_planner->setWeek(monday, {});
    reload();
}

void SchedulePage::reload()
{
    if (!m_state->isConnected())
        return;

    m_state->request(Protocol::Cmd::ListSchedules, {}, [this](const QJsonValue &data) {
        m_schedules.clear();
        for (const QJsonValue &v : data.toArray()) {
            const Schedule s = Protocol::scheduleFromJson(v.toObject());
            m_schedules.insert(s.id, s);
        }
        rebuildRules();
    });

    const QDate monday = m_monday;
    m_state->request(Protocol::Cmd::Agenda,
                     { { "from", monday.toString(Qt::ISODate) }, { "to", monday.addDays(6).toString(Qt::ISODate) } },
                     [this, monday](const QJsonValue &data) {
                         if (monday != m_monday)
                             return;  // тиждень уже перегорнули
                         QList<WeekPlanner::Entry> entries;
                         for (const QJsonValue &v : data.toArray()) {
                             const QJsonObject o = v.toObject();
                             WeekPlanner::Entry e;
                             e.scheduleId = o.value("scheduleId").toInt(-1);
                             e.profileId = o.value("profileId").toInt(-1);
                             e.title = o.value("profileName").toString();
                             e.start = QDateTime::fromString(o.value("start").toString(), Qt::ISODate);
                             e.end = QDateTime::fromString(o.value("end").toString(), Qt::ISODate);
                             e.strict = o.value("strict").toBool();
                             e.oneTime = o.value("oneTime").toBool();
                             entries << e;
                         }
                         m_planner->setWeek(monday, entries);
                     });
}

void SchedulePage::rebuildRules()
{
    // deleteLater: рядок може бути ще в стеку (діалог відкрито з його кліку)
    for (QWidget *w : std::as_const(m_ruleRows)) {
        w->hide();
        w->deleteLater();
    }
    m_ruleRows.clear();

    QList<Schedule> list = m_schedules.values();
    std::sort(list.begin(), list.end(), [](const Schedule &a, const Schedule &b) {
        if (a.enabled != b.enabled)
            return a.enabled;
        return a.startMinute < b.startMinute;
    });

    for (const Schedule &s : std::as_const(list)) {
        const auto profile = m_state->profile(s.profileId);
        auto *row = new RuleRow(
            s, profile ? profile->name : QString("Unknown space"), [this, s] { edit(s); },
            [this, s](bool on) { setEnabled(s, on); }, this);
        m_rules->insertWidget(m_rules->count() - 1, row);
        m_ruleRows << row;
    }
    if (list.isEmpty()) {
        auto *none = label("Nothing scheduled yet.", sans(14), Color::muted, this);
        none->setWordWrap(true);
        m_rules->insertWidget(0, none);
        m_ruleRows << none;
    }
    m_rulesCount->setText(list.isEmpty() ? QString() : QString::number(list.size()));
}

void SchedulePage::setEnabled(Schedule schedule, bool enabled)
{
    schedule.enabled = enabled;
    m_state->request(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(schedule) } },
                     [this, enabled](const QJsonValue &) {
                         m_state->notify(enabled ? "Turned on" : "Paused");
                         m_state->schedulesEdited();
                     },
                     [this](const QString &error) {
                         m_state->notify(error, true);
                         reload();
                     });
}

void SchedulePage::edit(const Schedule &schedule, const QDate &suggestedDate)
{
    if (m_state->profiles().isEmpty()) {
        m_state->notify("Create a space first", true);
        return;
    }
    ScheduleDialog dialog(m_state, schedule, window(), suggestedDate);
    dialog.exec();
}
