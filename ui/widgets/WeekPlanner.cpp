#include "WeekPlanner.h"

#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>

#include "theme/Theme.h"

namespace {
const int kTimeColumn = 48;
const int kHeader = 58;
const int kHourHeight = 40;
const char *kDays[] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
}

WeekPlanner::WeekPlanner(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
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
    return { kTimeColumn + 7 * 58, kHeader + (m_lastHour - m_firstHour) * kHourHeight + 8 };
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
    return Theme::profileColor(profileId);
}

void WeekPlanner::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    using namespace Theme;
    const QColor grid = withAlpha(Color::text, 16), muted = Color::muted, text = Color::text,
                 accent = Color::accentBright;

    // заголовки днів
    for (int d = 0; d < 7; ++d) {
        const QRectF col = dayColumn(d);
        const QDate date = m_monday.addDays(d);
        const bool today = m_now.isValid() && date == m_now.date();
        if (today) {
            p.setPen(Qt::NoPen);
            p.setBrush(withAlpha(Color::accent, 22));
            p.drawRect(QRectF(col.left(), 0, col.width(), height()));
        }
        p.setFont(caps(9));
        p.setPen(today ? accent : muted);
        p.drawText(QRectF(col.left(), 4, col.width(), 16), Qt::AlignCenter, QString::fromUtf8(kDays[d]));
        p.setFont(display(18, QFont::Medium));
        p.setPen(today ? accent : text);
        p.drawText(QRectF(col.left(), 20, col.width(), 32), Qt::AlignCenter, QString::number(date.day()));
    }

    // сітка годин
    p.setFont(mono(11));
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
        fill.setAlpha(e.end < m_now ? 30 : (e.scheduleId == m_hoverId ? 95 : 62));
        QPainterPath path;
        path.addRoundedRect(box, 6, 6);
        p.fillPath(path, fill);
        p.fillRect(QRectF(box.left(), box.top() + 3, 3, box.height() - 6), c);
        if (e.oneTime) {
            QPen dashed(c, 1, Qt::DashLine);
            p.setPen(dashed);
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }

        const QRectF inner = box.adjusted(8, 4, -4, -2);
        p.setFont(sans(12, QFont::DemiBold));
        p.setPen(text);
        p.drawText(QRectF(inner.left(), inner.top(), inner.width(), 17), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(e.title, Qt::ElideRight, int(inner.width())));
        if (e.strict) {
            // замкнений запис: крапка в нижньому правому куті
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(QPointF(box.right() - 7, box.bottom() - 7), 2.6, 2.6);
        }
        if (box.height() > 34) {
            p.setFont(mono(10));
            p.setPen(muted);
            QString time = e.start.toString("HH:mm") + "–" + e.end.toString("HH:mm");
            if (p.fontMetrics().horizontalAdvance(time) > inner.width()) {
                auto shortTime = [](const QTime &t) { return t.minute() ? t.toString("H:mm") : t.toString("H"); };
                time = shortTime(e.start.time()) + "–" + shortTime(e.end.time());
            }
            p.drawText(inner.adjusted(0, 19, 0, 0), Qt::AlignLeft | Qt::AlignTop, time);
        }
    }

    // підказка під курсором і новий запис, який тягнуть
    const bool hasDraft = m_dragging && m_dragDay >= 0;
    int draftDay = m_dragDay, draftStart = m_dragStart, draftEnd = m_dragEnd;
    if (!hasDraft && m_hoverId < 0 && m_hoverPoint.y() > kHeader && dayAt(m_hoverPoint.x()) >= 0) {
        draftDay = dayAt(m_hoverPoint.x());
        draftStart = minuteAt(m_hoverPoint.y());
        draftEnd = draftStart + 60;
    }
    if (draftDay >= 0 && (hasDraft || m_hoverPoint.y() > kHeader)) {
        const QRectF col = dayColumn(draftDay);
        const qreal y0 = kHeader + (draftStart / 60.0 - m_firstHour) * kHourHeight;
        const qreal y1 = kHeader + (draftEnd / 60.0 - m_firstHour) * kHourHeight;
        const QRectF box(col.left() + 3, y0 + 1, col.width() - 6, y1 - y0 - 2);
        QPen dashed(withAlpha(Color::accent, hasDraft ? 220 : 90), 1, Qt::DashLine);
        dashed.setDashPattern({ 3, 3 });
        p.setPen(dashed);
        p.setBrush(withAlpha(Color::accent, hasDraft ? 40 : 12));
        p.drawRoundedRect(box, 6, 6);
        p.setFont(hasDraft ? mono(11) : sans(16));
        p.setPen(hasDraft ? Color::accentBright : withAlpha(Color::accent, 160));
        auto shortTime = [](int minutes) {
            const QTime t = QTime(0, 0).addSecs(minutes * 60);
            return t.minute() ? t.toString("H:mm") : t.toString("H");
        };
        const QString label = hasDraft ? QString("%1–%2").arg(shortTime(draftStart), shortTime(draftEnd))
                                       : QStringLiteral("+");
        p.drawText(box.adjusted(8, 4, -4, -2), hasDraft ? (Qt::AlignLeft | Qt::AlignTop) : Qt::AlignCenter, label);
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

const WeekPlanner::Entry *WeekPlanner::entryAt(const QPointF &pos) const
{
    for (const Entry &e : m_entries) {
        const int day = m_monday.daysTo(e.start.date());
        if (day < 0 || day > 6)
            continue;
        const QRectF col = dayColumn(day);
        const QTime endTime = e.end.date() == e.start.date() ? e.end.time() : QTime(23, 59);
        const QRectF box(col.left() + 3, yFor(e.start.time()), col.width() - 6, yFor(endTime) - yFor(e.start.time()));
        if (box.contains(pos))
            return &e;
    }
    return nullptr;
}

int WeekPlanner::dayAt(qreal x) const
{
    for (int d = 0; d < 7; ++d)
        if (x >= dayColumn(d).left() && x < dayColumn(d).right())
            return d;
    return -1;
}

int WeekPlanner::minuteAt(qreal y) const
{
    const int minutes = int(((y - kHeader) / kHourHeight + m_firstHour) * 60);
    return qBound(m_firstHour * 60, minutes / 15 * 15, m_lastHour * 60 - 15);
}

void WeekPlanner::mouseMoveEvent(QMouseEvent *event)
{
    m_hoverPoint = event->position();
    if (m_dragging) {
        const int minute = minuteAt(event->position().y()) + 15;
        m_dragEnd = qBound(m_dragStart + 15, minute, m_lastHour * 60);
        update();
        return;
    }
    const Entry *e = entryAt(event->position());
    const int id = e ? e->scheduleId : -1;
    const bool onGrid = !e && event->position().y() > kHeader && dayAt(event->position().x()) >= 0;
    setCursor(e ? Qt::PointingHandCursor : onGrid ? Qt::CrossCursor : Qt::ArrowCursor);
    m_hoverId = id;
    update();
}

void WeekPlanner::leaveEvent(QEvent *)
{
    m_hoverId = -1;
    m_hoverPoint = { -1, -1 };
    update();
}

void WeekPlanner::mousePressEvent(QMouseEvent *event)
{
    if (const Entry *e = entryAt(event->position())) {
        emit entryClicked(e->scheduleId);
        return;
    }
    const int day = dayAt(event->position().x());
    if (day < 0 || event->position().y() <= kHeader)
        return;
    m_dragging = true;
    m_dragDay = day;
    m_dragStart = minuteAt(event->position().y());
    m_dragEnd = m_dragStart + 60;
    update();
}

void WeekPlanner::mouseReleaseEvent(QMouseEvent *)
{
    if (!m_dragging)
        return;
    m_dragging = false;
    const QDate day = m_monday.addDays(m_dragDay);
    const int start = m_dragStart, duration = m_dragEnd - m_dragStart;
    m_dragDay = -1;
    update();
    emit createRequested(day, start, duration);
}
