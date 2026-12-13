#include "StatsPage.h"

#include <QGridLayout>
#include <QJsonArray>
#include <QLabel>
#include <QMap>
#include <QPainter>
#include <QVBoxLayout>

#include "AppState.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/ActivityHeatmap.h"
#include "widgets/Elements.h"

using namespace Theme;

// число з підписом, над ним тонка золота лінія
class StatTile : public QWidget
{
public:
    StatTile(const QString &title, QWidget *parent)
        : QWidget(parent)
        , m_title(title)
    {
        setMinimumHeight(108);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void set(const QString &value, const QString &unit, const QString &foot = {})
    {
        m_value = value;
        m_unit = unit;
        m_foot = foot;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        p.setFont(caps(8));
        p.setPen(Color::accent);
        p.drawText(QRect(0, 12, width(), 16), Qt::AlignLeft | Qt::AlignVCenter, m_title);

        const QFont big = display(32, QFont::Light);
        p.setFont(big);
        p.setPen(Color::text);
        const int baseline = 70;
        p.drawText(0, baseline, m_value);
        p.setFont(sans(14));
        p.setPen(Color::textSoft);
        p.drawText(QFontMetrics(big).horizontalAdvance(m_value) + 8, baseline, m_unit);

        if (!m_foot.isEmpty()) {
            p.setFont(sans(12));
            p.setPen(Color::muted);
            p.drawText(QRect(0, 80, width(), 18), Qt::AlignLeft | Qt::AlignVCenter, m_foot);
        }
    }

private:
    QString m_title, m_value, m_unit, m_foot;
};

// середній час за днями тижня
class WeekRhythm : public QWidget
{
public:
    explicit WeekRhythm(QWidget *parent)
        : QWidget(parent)
    {
        setMinimumHeight(150);
    }

    void setValues(const QList<qreal> &minutes)
    {
        m_minutes = minutes;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        static const char *days[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
        qreal maxV = 1;
        int best = -1;
        for (int i = 0; i < m_minutes.size(); ++i) {
            if (m_minutes[i] > 0 && (best < 0 || m_minutes[i] > m_minutes[best]))
                best = i;
            maxV = qMax(maxV, m_minutes[i]);
        }
        const qreal bottom = height() - 26, top = 30;
        const qreal slot = width() / 7.0;

        // лінія горизонту
        p.setPen(QPen(withAlpha(Color::text, 22), 1));
        p.drawLine(QPointF(0, bottom + 0.5), QPointF(width(), bottom + 0.5));

        for (int i = 0; i < 7; ++i) {
            const qreal v = i < m_minutes.size() ? m_minutes[i] : 0;
            const qreal cx = slot * (i + 0.5);
            const qreal y = bottom - (bottom - top) * v / maxV;
            const bool isBest = i == best;
            const qreal r = v > 0 ? 3 + 6 * v / maxV : 1.5;

            // «стебло» від горизонту до планети
            QLinearGradient stem(cx, bottom, cx, y);
            stem.setColorAt(0, withAlpha(Color::text, 10));
            stem.setColorAt(1, withAlpha(isBest ? Color::accentBright : Color::text, isBest ? 160 : 70));
            p.setPen(QPen(QBrush(stem), 1));
            p.drawLine(QPointF(cx, bottom), QPointF(cx, y + r));

            if (isBest) {
                QRadialGradient glow(QPointF(cx, y), r * 3);
                glow.setColorAt(0, withAlpha(Color::accentBright, 120));
                glow.setColorAt(1, withAlpha(Color::accentBright, 0));
                p.setPen(Qt::NoPen);
                p.setBrush(glow);
                p.drawEllipse(QPointF(cx, y), r * 3, r * 3);
                p.setPen(QPen(withAlpha(Color::accentBright, 150), 1));
                p.setBrush(Qt::NoBrush);
                p.save();
                p.translate(cx, y);
                p.rotate(-18);
                p.drawEllipse(QPointF(0, 0), r * 2.1, r * 0.7);
                p.restore();
            }
            QRadialGradient ball(QPointF(cx - r * 0.3, y - r * 0.3), r * 1.2);
            ball.setColorAt(0, isBest ? QColor("#FFFFFF") : Color::textSoft);
            ball.setColorAt(1, isBest ? Color::accent : withAlpha(Color::accent, 140));
            p.setPen(Qt::NoPen);
            p.setBrush(ball);
            p.drawEllipse(QPointF(cx, y), r, r);

            if (v > 0) {
                p.setFont(mono(10));
                p.setPen(isBest ? Color::accentBright : Color::muted);
                const QString text = v >= 60 ? QString("%1h").arg(QString::number(v / 60.0, 'f', 1))
                                             : v < 1 ? QString("<1m") : QString("%1m").arg(qRound(v));
                p.drawText(QRectF(cx - 30, y - r - 20, 60, 14), Qt::AlignCenter, text);
            }
            p.setFont(caps(7));
            p.setPen(isBest ? Color::accentBright : Color::textSoft);
            p.drawText(QRectF(cx - 30, bottom + 8, 60, 16), Qt::AlignCenter, QString::fromLatin1(days[i]));
        }
    }

private:
    QList<qreal> m_minutes;
};

namespace {

QPair<QString, QString> splitDuration(qint64 secs)
{
    const qint64 mins = secs / 60;
    if (mins < 60)
        return { QString::number(mins), mins == 1 ? "minute" : "minutes" };
    if (mins < 600) {
        QString hours = QString::number(mins / 60.0, 'f', 1);
        if (hours.endsWith(".0"))
            hours.chop(2);
        return { hours, "hours" };
    }
    const qint64 h = mins / 60;
    return { QString::number(h), "hours" };
}

} // namespace

StatsPage::StatsPage(AppState *state, QWidget *parent)
    : Spread(4, "Stats", parent)
    , m_state(state)
{
    // ліва сторінка
    left()->addWidget(new PageHeader(4, "Stats", "Time spent in spaces", this));
    left()->addSpacing(26);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(28);
    grid->setVerticalSpacing(14);
    m_today = new StatTile("Today", this);
    m_week = new StatTile("Last 7 days", this);
    m_total = new StatTile("All time", this);
    m_streak = new StatTile("Streak", this);
    grid->addWidget(m_today, 0, 0);
    grid->addWidget(m_week, 0, 1);
    grid->addWidget(m_total, 1, 0);
    grid->addWidget(m_streak, 1, 1);
    left()->addLayout(grid);
    left()->addSpacing(24);

    left()->addWidget(label("Weekly rhythm", sans(14, QFont::Medium), Color::text, this));
    left()->addSpacing(4);
    left()->addWidget(label("Average per weekday, last 12 weeks", sans(13), Color::muted, this));
    m_rhythm = new WeekRhythm(this);
    left()->addWidget(m_rhythm, 1);

    // права сторінка
    right()->addWidget(label("Last 6 months", sans(14, QFont::Medium), Color::text, this));
    right()->addSpacing(4);
    right()->addWidget(label("One dot per day. 15+ minutes counts toward the streak.", sans(13),
                             Color::muted, this));
    right()->addSpacing(22);
    m_heatmap = new ActivityHeatmap(26, this);
    right()->addWidget(m_heatmap, 0, Qt::AlignLeft);
    right()->addSpacing(34);
    right()->addWidget(new Ornament(this));
    right()->addSpacing(26);
    m_verdict = label({}, display(20, QFont::Normal), Color::accentBright, this);
    m_verdict->setWordWrap(true);
    right()->addWidget(m_verdict);
    right()->addStretch();

    connect(m_state, &AppState::statusChanged, this, [this] {
        if (isVisible())
            reload();
    });
}

void StatsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    reload();
}

void StatsPage::reload()
{
    if (!m_state->isConnected())
        return;
    m_state->request(Protocol::Cmd::Stats, {}, [this](const QJsonValue &data) {
        const QJsonObject stats = data.toObject();
        QMap<QDate, qint64> days;
        for (const QJsonValue &v : stats.value("days").toArray())
            days[QDate::fromString(v["date"].toString(), Qt::ISODate)] = v["secs"].toInteger();
        m_heatmap->setData(days);

        const auto today = splitDuration(stats.value("todaySecs").toInteger());
        m_today->set(today.first, today.second);
        const qint64 weekSecs = stats.value("weekSecs").toInteger();
        const auto week = splitDuration(weekSecs);
        m_week->set(week.first, week.second, weekSecs / 7 < 60 ? QString("under a minute a day")
                                                       : QString("about %1 a day").arg(formatDuration(weekSecs / 7)));
        const auto total = splitDuration(stats.value("totalSecs").toInteger());
        m_total->set(total.first, total.second);
        const int streak = stats.value("currentStreak").toInt();
        m_streak->set(QString::number(streak), streak == 1 ? "day" : "days",
                      QString("longest: %1").arg(plural(stats.value("longestStreak").toInt(), "day", "days")));

        // ритм: середнє за останні 12 тижнів
        const QDate today0 = QDate::currentDate();
        QList<qreal> sums(7, 0);
        QList<int> counts(7, 0);
        for (int i = 0; i < 84; ++i) {
            const QDate d = today0.addDays(-i);
            sums[d.dayOfWeek() - 1] += days.value(d) / 60.0;
            counts[d.dayOfWeek() - 1] += 1;
        }
        QList<qreal> avg;
        int best = -1;
        for (int i = 0; i < 7; ++i) {
            avg << (counts[i] ? sums[i] / counts[i] : 0);
            if (avg[i] > 0 && (best < 0 || avg[i] > avg[best]))
                best = i;
        }
        m_rhythm->setValues(avg);
        static const char *names[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
        if (best < 0)
            m_verdict->setText("No sessions yet.");
        else if (avg[best] < 1)  // кілька хвилин даних — «0 min on average» звучить дивно
            m_verdict->setText("Too early to tell which day works best.");
        else
            m_verdict->setText(QString("Best day: %1, %2 on average.")
                                   .arg(QString::fromLatin1(names[best]), formatDuration(qint64(avg[best] * 60))));
    });
}
