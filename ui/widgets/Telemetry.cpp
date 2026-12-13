#include "Telemetry.h"

#include <QPainter>
#include <QPainterPath>

#include "theme/Theme.h"

using namespace Theme;

namespace {

void star(QPainter &p, const QPointF &c, qreal r, const QColor &color)
{
    QRadialGradient glow(c, r * 4);
    glow.setColorAt(0, withAlpha(color, 130));
    glow.setColorAt(1, withAlpha(color, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(c, r * 4, r * 4);
    p.setPen(QPen(withAlpha(color, 200), 1, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(c + QPointF(-r * 2.6, 0), c + QPointF(r * 2.6, 0));
    p.drawLine(c + QPointF(0, -r * 2.6), c + QPointF(0, r * 2.6));
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(c, r, r);
}

void lockGlyph(QPainter &p, const QPointF &c, const QColor &color)
{
    p.setPen(QPen(color, 1.3, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(c.x() - 3.2, c.y() - 7.5, 6.4, 7), 0, 180 * 16);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(QRectF(c.x() - 4.8, c.y() - 3.5, 9.6, 7.5), 1.5, 1.5);
}

} // namespace

// ---------- SessionTelemetry ----------

SessionTelemetry::SessionTelemetry(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(190);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_tick.setInterval(1000);
    connect(&m_tick, &QTimer::timeout, this, qOverload<>(&QWidget::update));
}

void SessionTelemetry::setSession(int sites, int apps, const QDateTime &start, const QDateTime &end,
                                  const QString &openedBy, bool strict)
{
    m_sites = sites;
    m_apps = apps;
    m_start = start;
    m_end = end;
    m_openedBy = openedBy;
    m_strict = strict;
    update();
}

void SessionTelemetry::showEvent(QShowEvent *)
{
    m_tick.start();
}

void SessionTelemetry::hideEvent(QHideEvent *)
{
    m_tick.stop();
}

void SessionTelemetry::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QDateTime now = QDateTime::currentDateTime();
    const bool timed = m_end.isValid() && m_start.isValid() && m_start < m_end;

    // три показники
    const qint64 leftMin = timed ? qMax<qint64>(0, (now.secsTo(m_end) + 59) / 60) : -1;
    const qint64 elapsedMin = m_start.isValid() ? qMax<qint64>(0, m_start.secsTo(now) / 60) : 0;
    struct Stat { QString value; QString label; };
    const Stat stats[] = {
        { QString::number(m_sites), m_sites == 1 ? "site blocked" : "sites blocked" },
        { QString::number(m_apps), m_apps == 1 ? "app paused" : "apps paused" },
        { QString::number(timed ? leftMin : elapsedMin), timed ? "min left" : "min so far" },
    };
    const qreal colW = width() / 3.0;
    for (int i = 0; i < 3; ++i) {
        const qreal x = i * colW + (i > 0 ? 22 : 0);
        p.setFont(display(40, QFont::Light));
        p.setPen(Color::text);
        p.drawText(QPointF(x, 50), stats[i].value);
        p.setFont(caps(8));
        p.setPen(Color::muted);
        p.drawText(QPointF(x, 72), stats[i].label);
    }

    // орбітальна шкала часу
    const qreal y = 140;
    const qreal x0 = 6, x1 = width() - 6;
    qreal t = 0;
    if (timed)
        t = qBound<qreal>(0, m_start.msecsTo(now) / qreal(m_start.msecsTo(m_end)), 1);
    else if (m_start.isValid())
        t = qBound<qreal>(0.04, m_start.secsTo(now) / 7200.0, 0.92);
    const qreal xn = x0 + (x1 - x0) * t;

    p.setFont(caps(7));
    p.setPen(Color::faint);
    p.drawText(QPointF(x0, y - 22), "started by " + m_openedBy);
    if (timed) {
        const QString pct = QString("%1%").arg(qRound(t * 100));
        p.drawText(QPointF(x1 - QFontMetricsF(p.font()).horizontalAdvance(pct), y - 22), pct);
    }

    QPen rest(withAlpha(Color::text, 40), 1);
    if (!timed)
        rest.setDashPattern({ 2, 4 });
    p.setPen(rest);
    p.drawLine(QPointF(xn, y), QPointF(x1, y));
    QLinearGradient done(x0, 0, xn, 0);
    done.setColorAt(0, withAlpha(Color::accent, 40));
    done.setColorAt(1, Color::accent);
    p.setPen(QPen(QBrush(done), 1.6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(x0, y), QPointF(xn, y));

    // вузли: початок, кінець (або замок), зірка «зараз»
    p.setPen(QPen(withAlpha(Color::accent, 160), 1.2));
    p.setBrush(Color::bg);
    p.drawEllipse(QPointF(x0, y), 3.5, 3.5);
    if (m_strict && timed) {
        p.setPen(Qt::NoPen);
        p.setBrush(Color::bg);
        p.drawEllipse(QPointF(x1, y), 8, 8);
        lockGlyph(p, QPointF(x1, y + 1.5), Color::accent);
    } else {
        p.setPen(QPen(withAlpha(Color::text, 120), 1.2));
        p.setBrush(Color::bg);
        p.drawEllipse(QPointF(x1, y), 3.5, 3.5);
    }
    star(p, QPointF(xn, y), 2.6, Color::accentBright);

    // підписи часу під шкалою
    p.setFont(mono(12));
    p.setPen(Color::textSoft);
    if (m_start.isValid())
        p.drawText(QPointF(x0 - 2, y + 26), m_start.toString("HH:mm"));
    const QString endText = timed ? m_end.toString("HH:mm") : QString::fromUtf8("∞");
    p.drawText(QPointF(x1 + 2 - QFontMetricsF(p.font()).horizontalAdvance(endText), y + 26), endText);
    // «зараз» підписуємо, лише коли він не налазить на час початку чи кінця
    // і не повторює його ж (перші хвилини сесії)
    const QString nowText = now.toString("HH:mm");
    const qreal nowW = QFontMetricsF(p.font()).horizontalAdvance(nowText);
    const qreal nowX = xn - nowW / 2;
    const bool sameAsEdge = (m_start.isValid() && nowText == m_start.toString("HH:mm")) || nowText == endText;
    if (!sameAsEdge && nowX > x0 + nowW + 12 && nowX + nowW < x1 - nowW - 12) {
        p.setPen(Color::accentBright);
        p.drawText(QPointF(nowX, y + 26), nowText);
    }
}

// ---------- NextUp ----------

NextUp::NextUp(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(32);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void NextUp::setNext(const QString &name, const QString &when, int profileId)
{
    m_name = name;
    m_when = when;
    m_profileId = profileId;
    update();
}

void NextUp::setNone()
{
    m_name.clear();
    m_when.clear();
    m_profileId = -1;
    update();
}

void NextUp::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QFont f = sans(14);
    p.setFont(f);
    const QFontMetricsF fm(f);
    const qreal y = height() - 14;
    if (m_name.isEmpty()) {
        p.setPen(Color::faint);
        p.drawText(QPointF(0, y), "Nothing else scheduled this week.");
        return;
    }
    // «Next: Rest, tomorrow at 17:00»
    qreal x = 0;
    p.setPen(Color::muted);
    p.drawText(QPointF(x, y), "Next: ");
    x += fm.horizontalAdvance("Next: ");
    p.setPen(Color::text);
    p.drawText(QPointF(x, y), m_name);
    x += fm.horizontalAdvance(m_name);
    p.setPen(Color::muted);
    p.drawText(QPointF(x, y), ", " + m_when);
}
