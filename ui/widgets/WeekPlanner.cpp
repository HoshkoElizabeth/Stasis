#include "WeekPlanner.h"

#include <QPainter>
#include <QPainterPath>

namespace {
const int kTimeColumn = 48;
const int kHeader = 44;
const int kHourHeight = 34;
const char *kDays[] = { "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Нд" };
}

WeekPlanner::WeekPlanner(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(sizeHint());
}

void WeekPlanner::setWeek(const QDate &monday, const QList<Entry> &entries, const QDateTime &now)
{
    m_monday = monday;
    m_entries = entries;
    m_now = now;

    // розтягуємо сітку, якщо сесія раніше 7:00 чи пізніше 23:00
    m_firstHour = 7;
    m_lastHour = 23;
    for (const Entry &e : entries) {
        m_firstHour = qMin(m_firstHour, e.start.time().hour());
        if (e.end.date() == e.start.date())
            m_lastHour = qMax(m_lastHour, e.end.time().hour() + (e.end.time().minute() > 0 ? 1 : 0));
    }
    setMinimumSize(sizeHint());
    update();
}

QSize WeekPlanner::sizeHint() const
{
    return { kTimeColumn + 7 * 110, kHeader + (m_lastHour - m_firstHour) * kHourHeight + 8 };
}

QRectF WeekPlanner::dayColumn(int day) const
{
    const qreal w = (width() - kTimeColumn) / 7.0;
    return { kTimeColumn + day * w, qreal(kHeader), w, qreal(height() - kHeader) };
}

qreal WeekPlanner::yFor(const QTime &time) const
{
    return kHeader + (time.hour() - m_firstHour + time.minute() / 60.0) * kHourHeight;
}

QColor WeekPlanner::colorFor(int profileId) const
{
    static const QColor palette[] = { QColor("#4C8DFF"), QColor("#7C6CF2"), QColor("#2EC4B6"),
                                      QColor("#F2A65A"), QColor("#E86A92"), QColor("#8BC34A") };
    return palette[qAbs(profileId) % 6];
}

void WeekPlanner::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor grid("#232838"), muted("#8A90A6"), text("#E6E8EF"), accent("#7FE3FF");
    QFont base = font();

    // заголовки днів
    for (int d = 0; d < 7; ++d) {
        const QRectF col = dayColumn(d);
        const QDate date = m_monday.addDays(d);
        const bool today = m_now.isValid() && date == m_now.date();
        QFont f = base;
        f.setPointSizeF(base.pointSizeF() * 0.85);
        p.setFont(f);
        p.setPen(today ? accent : muted);
        p.drawText(QRectF(col.left(), 2, col.width(), 18), Qt::AlignCenter, QString::fromUtf8(kDays[d]));
        f.setPointSizeF(base.pointSizeF() * 1.15);
        f.setBold(true);
        p.setFont(f);
        p.setPen(today ? accent : text);
        p.drawText(QRectF(col.left(), 18, col.width(), 22), Qt::AlignCenter, QString::number(date.day()));
    }

    // сітка годин
    QFont small = base;
    small.setPointSizeF(base.pointSizeF() * 0.8);
    p.setFont(small);
    for (int h = m_firstHour; h <= m_lastHour; ++h) {
        const qreal y = yFor(QTime(h % 24, 0));
        p.setPen(grid);
        p.drawLine(QPointF(kTimeColumn, y), QPointF(width(), y));
        p.setPen(muted);
        p.drawText(QRectF(0, y - 8, kTimeColumn - 8, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1:00").arg(h % 24, 2, 10, QChar('0')));
    }
    for (int d = 0; d <= 7; ++d) {
        const qreal x = d < 7 ? dayColumn(d).left() : width() - 1;
        p.setPen(grid);
        p.drawLine(QPointF(x, kHeader), QPointF(x, height()));
    }

    // сесії
    for (const Entry &e : std::as_const(m_entries)) {
        const int day = m_monday.daysTo(e.start.date());
        if (day < 0 || day > 6)
            continue;
        const QRectF col = dayColumn(day);
        const QTime endTime = e.end.date() == e.start.date() ? e.end.time() : QTime(23, 59);
        QRectF box(col.left() + 3, yFor(e.start.time()) + 1, col.width() - 6,
                   yFor(endTime) - yFor(e.start.time()) - 2);

        const QColor c = colorFor(e.profileId);
        QColor fill = c;
        fill.setAlpha(e.end < m_now ? 45 : 70);
        QPainterPath path;
        path.addRoundedRect(box, 6, 6);
        p.fillPath(path, fill);
        p.fillRect(QRectF(box.left(), box.top() + 3, 3, box.height() - 6), c);
        if (e.oneTime) {
            QPen dashed(c, 1, Qt::DashLine);
            p.setPen(dashed);
            p.drawPath(path);
        }

        const QRectF inner = box.adjusted(9, 4, -4, -2);
        QFont title = base;
        title.setPointSizeF(base.pointSizeF() * 0.85);
        title.setBold(true);
        p.setFont(title);
        p.setPen(text);
        p.drawText(inner, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                   (e.strict ? QString::fromUtf8("🔒 ") : QString()) + e.title);
        if (box.height() > 34) {
            QFont t = base;
            t.setPointSizeF(base.pointSizeF() * 0.78);
            p.setFont(t);
            p.setPen(muted);
            p.drawText(inner.adjusted(0, 17, 0, 0), Qt::AlignLeft | Qt::AlignTop,
                       e.start.toString("HH:mm") + "–" + e.end.toString("HH:mm"));
        }
    }

    // лінія поточного часу
    if (m_now.isValid()) {
        const int day = m_monday.daysTo(m_now.date());
        if (day >= 0 && day < 7 && m_now.time().hour() >= m_firstHour && m_now.time().hour() < m_lastHour) {
            const QRectF col = dayColumn(day);
            const qreal y = yFor(m_now.time());
            p.setPen(QPen(accent, 2));
            p.drawLine(QPointF(col.left(), y), QPointF(col.right(), y));
            p.setBrush(accent);
            p.setPen(Qt::NoPen);
            p.drawEllipse(QPointF(col.left(), y), 4, 4);
        }
    }
}
