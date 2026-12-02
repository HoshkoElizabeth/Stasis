#include "ActivityHeatmap.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

#include "stats/UsageStats.h"

namespace {
const int kWeeks = 53;
const int kCell = 12;
const int kGap = 3;
const int kLeft = 28;    // місце для назв днів
const int kTop = 18;     // місце для назв місяців
const int kBottom = 26;  // легенда

const char *kMonths[] = { "січ", "лют", "бер", "кві", "тра", "чер",
                          "лип", "сер", "вер", "жов", "лис", "гру" };
const char *kMonthsGenitive[] = { "січня", "лютого", "березня", "квітня", "травня", "червня",
                                  "липня", "серпня", "вересня", "жовтня", "листопада", "грудня" };

QString formatTime(qint64 secs)
{
    if (secs <= 0)
        return QObject::tr("Без середовищ");
    const qint64 h = secs / 3600, m = (secs % 3600) / 60;
    return h > 0 ? QObject::tr("%1 год %2 хв у середовищах").arg(h).arg(m) : QObject::tr("%1 хв у середовищах").arg(qMax<qint64>(1, m));
}
}

ActivityHeatmap::ActivityHeatmap(QWidget *parent)
    : QWidget(parent)
    , m_today(QDate::currentDate())
    , m_levels{ QColor("#1B2030"), QColor("#16365A"), QColor("#1F5C9A"), QColor("#3D8BFF"), QColor("#9AD8FF") }
    , m_text("#8A90A6")
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void ActivityHeatmap::setData(const QMap<QDate, qint64> &secsByDay, const QDate &today)
{
    m_secs = secsByDay;
    m_today = today;
    update();
}

QSize ActivityHeatmap::sizeHint() const
{
    return { kLeft + kWeeks * (kCell + kGap), kTop + 7 * (kCell + kGap) + kBottom };
}

QDate ActivityHeatmap::firstDay() const
{
    // понеділок тижня, що був 52 тижні тому
    const QDate thisMonday = m_today.addDays(1 - m_today.dayOfWeek());
    return thisMonday.addDays(-7 * (kWeeks - 1));
}

QRect ActivityHeatmap::cellRect(int week, int weekday) const
{
    return { kLeft + week * (kCell + kGap), kTop + weekday * (kCell + kGap), kCell, kCell };
}

void ActivityHeatmap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont small = font();
    small.setPointSizeF(small.pointSizeF() * 0.8);
    p.setFont(small);

    p.setPen(m_text);
    const char *weekdays[] = { "Пн", "", "Ср", "", "Пт", "", "" };
    for (int d = 0; d < 7; ++d)
        if (*weekdays[d])
            p.drawText(QRect(0, kTop + d * (kCell + kGap) - 2, kLeft - 6, kCell + 4),
                       Qt::AlignRight | Qt::AlignVCenter, QString::fromUtf8(weekdays[d]));

    const QDate start = firstDay();
    int lastMonth = -1;
    for (int w = 0; w < kWeeks; ++w) {
        const QDate monday = start.addDays(7 * w);
        if (monday.month() != lastMonth && monday.day() <= 7) {
            p.setPen(m_text);
            p.drawText(QPoint(kLeft + w * (kCell + kGap), kTop - 6), QString::fromUtf8(kMonths[monday.month() - 1]));
            lastMonth = monday.month();
        }
        for (int d = 0; d < 7; ++d) {
            const QDate date = monday.addDays(d);
            if (date > m_today)
                continue;
            p.setPen(Qt::NoPen);
            p.setBrush(m_levels[UsageStats::level(m_secs.value(date))]);
            p.drawRoundedRect(cellRect(w, d), 2.5, 2.5);
        }
    }

    // легенда
    const int y = kTop + 7 * (kCell + kGap) + 8;
    int x = width() - 5 * (kCell + kGap) - 48;
    p.setPen(m_text);
    p.drawText(QRect(x - 60, y - 2, 54, kCell + 4), Qt::AlignRight | Qt::AlignVCenter, tr("Менше"));
    for (int i = 0; i < 5; ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_levels[i]);
        p.drawRoundedRect(QRect(x + i * (kCell + kGap), y, kCell, kCell), 2.5, 2.5);
    }
    p.setPen(m_text);
    p.drawText(QRect(x + 5 * (kCell + kGap) + 4, y - 2, 60, kCell + 4), Qt::AlignLeft | Qt::AlignVCenter, tr("Більше"));
}

QDate ActivityHeatmap::dateAt(const QPoint &pos) const
{
    const int w = (pos.x() - kLeft) / (kCell + kGap);
    const int d = (pos.y() - kTop) / (kCell + kGap);
    if (pos.x() < kLeft || pos.y() < kTop || w >= kWeeks || d >= 7 || !cellRect(w, d).contains(pos))
        return {};
    const QDate date = firstDay().addDays(7 * w + d);
    return date <= m_today ? date : QDate();
}

void ActivityHeatmap::mouseMoveEvent(QMouseEvent *event)
{
    const QDate date = dateAt(event->position().toPoint());
    if (!date.isValid()) {
        QToolTip::hideText();
        return;
    }
    QToolTip::showText(event->globalPosition().toPoint(),
                       QString("%1 · %2 %3 %4")
                           .arg(formatTime(m_secs.value(date)))
                           .arg(date.day())
                           .arg(QString::fromUtf8(kMonthsGenitive[date.month() - 1]))
                           .arg(date.year()),
                       this);
}
