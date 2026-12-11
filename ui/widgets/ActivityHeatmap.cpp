#include "ActivityHeatmap.h"

#include <QMouseEvent>
#include <QLocale>
#include <QPainter>
#include <QToolTip>

#include "stats/UsageStats.h"
#include "theme/Theme.h"

namespace {
const int kCell = 14;
const int kGap = 3;
const int kLeft = 34;    // місце для назв днів
const int kTop = 22;     // місце для назв місяців
const int kBottom = 34;  // легенда

const char *kMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

QString formatTime(qint64 secs)
{
    if (secs <= 0)
        return QStringLiteral("No focus");
    const qint64 h = secs / 3600, m = (secs % 3600) / 60;
    return h > 0 ? QString("%1 h %2 min of focus").arg(h).arg(m) : QString("%1 min of focus").arg(qMax<qint64>(1, m));
}
}

ActivityHeatmap::ActivityHeatmap(int weeks, QWidget *parent)
    : QWidget(parent)
    , m_weeks(weeks)
    , m_today(QDate::currentDate())
    , m_levels{ QColor("#12141D"), QColor("#262B48"), QColor("#3D4787"), QColor("#7385E6"), QColor("#D3DAFF") }
    , m_text(Theme::Color::muted)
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
    return { kLeft + m_weeks * (kCell + kGap), kTop + 7 * (kCell + kGap) + kBottom };
}

QDate ActivityHeatmap::firstDay() const
{
    // понеділок тижня, що був 52 тижні тому
    const QDate thisMonday = m_today.addDays(1 - m_today.dayOfWeek());
    return thisMonday.addDays(-7 * (m_weeks - 1));
}

QRect ActivityHeatmap::cellRect(int week, int weekday) const
{
    return { kLeft + week * (kCell + kGap), kTop + weekday * (kCell + kGap), kCell, kCell };
}

void ActivityHeatmap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(Theme::sans(11));

    p.setPen(m_text);
    const char *weekdays[] = { "Mon", "", "Wed", "", "Fri", "", "" };
    for (int d = 0; d < 7; ++d)
        if (*weekdays[d])
            p.drawText(QRect(0, kTop + d * (kCell + kGap) - 2, kLeft - 6, kCell + 4),
                       Qt::AlignRight | Qt::AlignVCenter, QString::fromUtf8(weekdays[d]));

    const QDate start = firstDay();
    int lastMonth = -1;
    for (int w = 0; w < m_weeks; ++w) {
        const QDate monday = start.addDays(7 * w);
        if (monday.month() != lastMonth && monday.day() <= 7 && kLeft + w * (kCell + kGap) + 26 < width()) {
            p.setPen(m_text);
            p.setFont(Theme::display(10, QFont::Medium));
            p.setPen(Theme::Color::textSoft);
            p.drawText(QPoint(kLeft + w * (kCell + kGap), kTop - 8), QString::fromUtf8(kMonths[monday.month() - 1]));
            p.setFont(Theme::sans(11));
            lastMonth = monday.month();
        }
        for (int d = 0; d < 7; ++d) {
            const QDate date = monday.addDays(d);
            if (date > m_today)
                continue;
            // кожен день — зоря: що більше зосередженості, то більша й яскравіша
            const int level = UsageStats::level(m_secs.value(date));
            const QPointF c = QRectF(cellRect(w, d)).center();
            static const qreal radius[] = { 1.1, 2.4, 3.4, 4.6, 6.0 };
            p.setPen(Qt::NoPen);
            if (level >= 3) {
                QRadialGradient glow(c, radius[level] * 1.9);
                glow.setColorAt(0, Theme::withAlpha(m_levels[level], 90));
                glow.setColorAt(1, Theme::withAlpha(m_levels[level], 0));
                p.setBrush(glow);
                p.drawEllipse(c, radius[level] * 1.9, radius[level] * 1.9);
            }
            p.setBrush(level == 0 ? Theme::withAlpha(Theme::Color::text, 40) : m_levels[level]);
            p.drawEllipse(c, radius[level], radius[level]);
            if (date == m_today) {
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(Theme::Color::accentBright, 1));
                p.drawEllipse(c, 7.5, 7.5);
            }
        }
    }

    // легенда
    const int y = kTop + 7 * (kCell + kGap) + 14;
    int x = width() - 5 * (kCell + kGap) - 48;
    p.setPen(m_text);
    p.drawText(QRect(x - 60, y - 2, 54, kCell + 4), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("Less"));
    for (int i = 0; i < 5; ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_levels[i]);
        static const qreal legendRadius[] = { 1.1, 2.4, 3.4, 4.6, 6.0 };
        p.setBrush(i == 0 ? Theme::withAlpha(Theme::Color::text, 40) : m_levels[i]);
        p.drawEllipse(QRectF(x + i * (kCell + kGap), y, kCell, kCell).center(), legendRadius[i], legendRadius[i]);
    }
    p.setPen(m_text);
    p.drawText(QRect(x + 5 * (kCell + kGap) + 4, y - 2, 60, kCell + 4), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("More"));
}

QDate ActivityHeatmap::dateAt(const QPoint &pos) const
{
    const int w = (pos.x() - kLeft) / (kCell + kGap);
    const int d = (pos.y() - kTop) / (kCell + kGap);
    if (pos.x() < kLeft || pos.y() < kTop || w >= m_weeks || d >= 7 || !cellRect(w, d).contains(pos))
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
                       QString("%1 · %2").arg(formatTime(m_secs.value(date)), QLocale().toString(date, "MMMM d, yyyy")),
                       this);
}
