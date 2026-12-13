#include "StasisDial.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include "theme/Theme.h"

using namespace Theme;

namespace {

QString clockText(qint64 secs, bool withSeconds = true)
{
    secs = qMax<qint64>(0, secs);
    const qint64 h = secs / 3600, m = (secs % 3600) / 60, s = secs % 60;
    if (!withSeconds)
        return QString("%1:%2").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0'));
    return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}

QPointF polar(const QPointF &c, qreal r, qreal angleFromTopDeg)
{
    const qreal a = qDegreesToRadians(angleFromTopDeg - 90);
    return { c.x() + r * qCos(a), c.y() + r * qSin(a) };
}

} // namespace

StasisDial::StasisDial(QWidget *parent)
    : QWidget(parent)
{
    QSizePolicy sp(QSizePolicy::Preferred, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
    m_tick.setInterval(80);
    connect(&m_tick, &QTimer::timeout, this, qOverload<>(&QWidget::update));
}

void StasisDial::setIdle()
{
    m_active = false;
    m_name.clear();
    m_strict = false;
    update();
}

void StasisDial::setSession(const QString &name, const QDateTime &start, const QDateTime &end, bool strict)
{
    m_active = true;
    m_name = name;
    m_start = start;
    m_end = end;
    m_strict = strict;
    update();
}

void StasisDial::setNext(const QString &name, const QDateTime &start, const QString &when, const QColor &color)
{
    m_nextName = name;
    m_nextStart = start;
    m_nextWhen = when;
    m_nextColor = color;
    update();
}

void StasisDial::clearNext()
{
    m_nextName.clear();
    update();
}

void StasisDial::setDormant(bool dormant)
{
    m_dormant = dormant;
    if (dormant)
        m_tick.stop();
    else if (isVisible())
        m_tick.start();
    update();
}

void StasisDial::showEvent(QShowEvent *)
{
    if (!m_dormant)
        m_tick.start();
}

void StasisDial::hideEvent(QHideEvent *)
{
    m_tick.stop();
}

void StasisDial::drawDigits(QPainter &p, const QString &text, const QPointF &center, const QFont &font,
                            const QColor &color)
{
    // цифри в клітинках однакової ширини, щоб таймер не «танцював»
    const QFontMetricsF fm(font);
    qreal cell = 0;
    for (QChar c = '0'; c <= '9'; c = QChar(c.unicode() + 1))
        cell = qMax(cell, fm.horizontalAdvance(c));
    const qreal colon = fm.horizontalAdvance(':') + cell * 0.05;
    qreal total = 0;
    for (QChar c : text)
        total += c == ':' ? colon : cell;

    p.setFont(font);
    p.setPen(color);
    qreal x = center.x() - total / 2;
    const qreal baseline = center.y() + fm.capHeight() / 2;
    for (QChar c : text) {
        const qreal w = c == ':' ? colon : cell;
        const qreal adv = fm.horizontalAdvance(c);
        // двокрапку трохи піднімаємо: у Cormorant вона сидить низько
        p.drawText(QPointF(x + (w - adv) / 2, baseline - (c == ':' ? fm.capHeight() * 0.06 : 0)), QString(c));
        x += w;
    }
}

void StasisDial::drawLock(QPainter &p, const QPointF &c, qreal s, const QColor &color)
{
    p.save();
    p.setPen(QPen(color, s * 0.13, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    QPainterPath shackle;
    shackle.moveTo(c.x() - s * 0.28, c.y());
    shackle.lineTo(c.x() - s * 0.28, c.y() - s * 0.22);
    shackle.arcTo(QRectF(c.x() - s * 0.28, c.y() - s * 0.5, s * 0.56, s * 0.56), 180, -180);
    shackle.lineTo(c.x() + s * 0.28, c.y());
    p.drawPath(shackle);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(QRectF(c.x() - s * 0.42, c.y() - s * 0.04, s * 0.84, s * 0.6), s * 0.1, s * 0.1);
    p.restore();
}

namespace {

// освітлена частина диска: f = 1 повний місяць, 0 — новий; світло праворуч
QPainterPath litPath(const QPointF &c, qreal r, qreal f)
{
    QPainterPath path;
    if (f <= 0.001)
        return path;
    const QRectF disc(c.x() - r, c.y() - r, 2 * r, 2 * r);
    if (f >= 0.999) {
        path.addEllipse(disc);
        return path;
    }
    const qreal rx = r * qAbs(1 - 2 * f);
    const QRectF term(c.x() - rx, c.y() - r, 2 * rx, 2 * r);
    path.moveTo(c.x(), c.y() - r);
    path.arcTo(disc, 90, -180);                   // зверху праворуч донизу
    path.arcTo(term, 270, f > 0.5 ? -180 : 180);  // лінія термінатора назад угору
    path.closeSubpath();
    return path;
}

} // namespace

void StasisDial::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const qreal side = qMin(width(), height());
    const qreal k = side / 420.0;
    const QPointF origin((width() - side) / 2.0, (height() - side) / 2.0);
    const QDateTime now = QDateTime::currentDateTime();

    // фаза: частка освітленого диска
    qreal phase = 0.82;  // поза сесією — майже повний, спокійний
    qreal progress = -1;
    if (m_dormant) {
        phase = 0;
    } else if (m_active && m_end.isValid() && m_start.isValid() && m_start < m_end) {
        progress = qBound<qreal>(0, m_start.msecsTo(now) / qreal(m_start.msecsTo(m_end)), 1);
        phase = 1 - progress;  // спадає до серпика
    } else if (m_active) {
        // без обмеження: росте за дві години, далі повний
        phase = qBound<qreal>(0.06, m_start.secsTo(now) / 7200.0, 1);
    }

    const qreal R = 96 * k;
    const QPointF c(origin.x() + side / 2.0, origin.y() + 146 * k);

    // сяйво довкола, сильніше для повнішого місяця
    if (phase > 0) {
        QRadialGradient halo(c, R * 1.9);
        halo.setColorAt(0.0, QColor(210, 220, 255, int(60 * phase)));
        halo.setColorAt(0.5, QColor(150, 165, 255, int(18 * phase)));
        halo.setColorAt(1.0, QColor(150, 165, 255, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(c, R * 1.9, R * 1.9);
    }

    // орбіта: пунктирне коло, по якому біжить секундна намистина
    const qreal orbit = R + 22 * k;
    p.setBrush(Qt::NoBrush);
    QPen orbitPen(withAlpha(Color::accent, m_dormant ? 40 : 80), 1.2 * k);
    orbitPen.setDashPattern({ 1, 6 });
    orbitPen.setCapStyle(Qt::RoundCap);
    p.setPen(orbitPen);
    p.drawEllipse(c, orbit, orbit);

    // прогрес сесії тонкою дугою по орбіті
    if (progress >= 0) {
        p.setPen(QPen(withAlpha(Color::accent, 170), 1.6 * k, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(c.x() - orbit, c.y() - orbit, 2 * orbit, 2 * orbit), 90 * 16,
                  -int(progress * 360 * 16));
    }
    if (!m_dormant) {
        const qreal secs = now.time().second() + now.time().msec() / 1000.0;
        const QPointF bead = polar(c, orbit, secs * 6);
        p.setPen(Qt::NoPen);
        p.setBrush(withAlpha(Color::accentBright, 70));
        p.drawEllipse(bead, 6 * k, 6 * k);
        p.setBrush(Color::accentBright);
        p.drawEllipse(bead, 2.6 * k, 2.6 * k);
    }

    // темний диск («попелясте світло»)
    const QRectF disc(c.x() - R, c.y() - R, 2 * R, 2 * R);
    QRadialGradient dark(c + QPointF(-R * 0.3, -R * 0.3), R * 1.4);
    dark.setColorAt(0, QColor("#161925"));
    dark.setColorAt(1, QColor("#0B0D14"));
    p.setPen(QPen(withAlpha(Color::accent, m_dormant ? 35 : 60), 1));
    p.setBrush(dark);
    p.drawEllipse(disc);

    // освітлена частина з кратерами
    const QPainterPath lit = litPath(c, R, phase);
    if (!lit.isEmpty()) {
        QRadialGradient light(c + QPointF(R * 0.35, -R * 0.35), R * 1.6);
        light.setColorAt(0.0, QColor("#FFFFFF"));
        light.setColorAt(0.55, QColor("#DCE0EC"));
        light.setColorAt(1.0, QColor("#9EA4B8"));
        p.setPen(Qt::NoPen);
        p.setBrush(light);
        p.drawPath(lit);

        p.save();
        p.setClipPath(lit);
        // м'які «моря» і кратери, як на старій гравюрі
        const QList<QPair<QPointF, qreal>> craters = {
            { { -0.18, -0.22 }, 0.34 }, { { 0.32, 0.22 }, 0.30 }, { { -0.42, 0.38 }, 0.22 },
            { { 0.42, -0.45 }, 0.14 },  { { 0.08, 0.55 }, 0.12 }, { { 0.6, -0.05 }, 0.08 },
        };
        p.setPen(Qt::NoPen);
        for (const auto &cr : craters) {
            const QPointF cc = c + cr.first * R;
            const qreal rr = cr.second * R;
            QRadialGradient g(cc, rr);
            g.setColorAt(0.0, QColor(110, 116, 140, 70));
            g.setColorAt(0.7, QColor(110, 116, 140, 36));
            g.setColorAt(1.0, QColor(110, 116, 140, 0));
            p.setBrush(g);
            p.drawEllipse(cc, rr, rr);
        }
        // м'яка тінь уздовж термінатора
        QLinearGradient edge(c.x() - R, 0, c.x() + R, 0);
        edge.setColorAt(0, QColor(8, 9, 14, 140));
        edge.setColorAt(0.5, QColor(8, 9, 14, 0));
        p.fillRect(disc, edge);
        p.restore();
    }

    // текст під місяцем
    QString caption, big, under;
    if (m_dormant) {
        caption = QStringLiteral("offline");
        big = QString::fromUtf8("··:··");
        under.clear();
    } else if (!m_active) {
        caption = QStringLiteral("no session");
        big = now.toString("HH:mm");
        under = QLocale().toString(now.date(), "MMMM d");
    } else if (progress >= 0) {
        caption = m_name;
        big = clockText(now.secsTo(m_end));
        under = (m_strict ? QStringLiteral("locked until ") : QStringLiteral("until "))
                + m_end.toString("HH:mm");
    } else {
        caption = m_name;
        big = clockText(m_start.secsTo(now));
        under = QStringLiteral("no time limit");
    }

    // супутник: наступна сесія на орбіті, кут — її година на 12-годинному циферблаті
    if (!m_dormant && !m_nextName.isEmpty() && m_nextStart.isValid()) {
        const QTime t = m_nextStart.time();
        const qreal angle = ((t.hour() % 12) + t.minute() / 60.0) * 30.0;
        const QPointF sat = polar(c, orbit, angle);
        const QColor col = m_nextColor.isValid() ? m_nextColor : Color::accent;

        // крихітна планета з кільцем
        p.setPen(Qt::NoPen);
        p.setBrush(Color::bg);
        p.drawEllipse(sat, 7 * k, 7 * k);
        p.setBrush(col);
        p.drawEllipse(sat, 3.6 * k, 3.6 * k);
        p.save();
        p.translate(sat);
        p.rotate(-18);
        p.setPen(QPen(withAlpha(col, 200), 1));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(0, 0), 8 * k, 2.8 * k);
        p.restore();

        // підпис назовні від орбіти: назва, під нею «коли»
        const QPointF dir = (sat - c) / orbit;
        // біля верху й низу орбіти підпис ставимо збоку від супутника,
        // інакше назва вилазить за край віджета
        const bool nearPole = qAbs(dir.y()) > 0.6;
        const bool rightSide = nearPole ? true : sat.x() >= c.x();
        const QFont nf = sans(qRound(13 * k), QFont::Medium);
        const QFont wf = sans(qRound(11 * k));
        const qreal w = qMax(QFontMetricsF(nf).horizontalAdvance(m_nextName),
                             QFontMetricsF(wf).horizontalAdvance(m_nextWhen));
        qreal x, y;
        if (nearPole) {
            x = sat.x() + 16 * k;
            y = sat.y() - 7 * k;
        } else {
            const QPointF anchor = sat + dir * 20 * k + QPointF(dir.x() > 0 ? 4 * k : -4 * k, 0);
            x = rightSide ? anchor.x() : anchor.x() - w;
            y = anchor.y() - 4 * k;
        }
        y = qBound(10 * k, y, height() - 26 * k);
        x = qBound(2.0, x, width() - w - 4);
        p.setFont(nf);
        p.setPen(Color::text);
        p.drawText(QRectF(x, y - 8 * k, w + 2, 16 * k), (rightSide ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter,
                   m_nextName);
        p.setFont(wf);
        p.setPen(Color::muted);
        p.drawText(QRectF(x, y + 8 * k, w + 2, 15 * k), (rightSide ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter,
                   m_nextWhen);
    }

    const qreal textTop = c.y() + orbit + 34 * k;

    // зв'язка: назва зверху, великий час, праворуч стовпчик із двох дрібних рядків, унизу тихий рядок
    QString title, clock, side1, side2, foot;
    const QDateTime nowT = QDateTime::currentDateTime();
    if (m_dormant) {
        title = QStringLiteral("Offline");
        clock = QString::fromUtf8("··:··");
    } else if (!m_active) {
        title = QStringLiteral("No session");
        clock = nowT.toString("HH:mm");
        side1 = QLocale().toString(nowT.date(), "dddd");
        side2 = QLocale().toString(nowT.date(), "MMM d");
    } else if (progress >= 0) {
        title = m_name;
        const qint64 left = qMax<qint64>(0, nowT.secsTo(m_end));
        clock = QString("%1:%2").arg(left / 3600).arg((left % 3600) / 60, 2, 10, QChar('0'));
        side1 = QString("%1").arg(left % 60, 2, 10, QChar('0'));
        side2 = QStringLiteral("left");
        foot = "until " + m_end.toString("HH:mm") + (m_strict ? ", locked" : "");
    } else {
        title = m_name;
        const qint64 gone = qMax<qint64>(0, m_start.secsTo(nowT));
        clock = QString("%1:%2").arg(gone / 3600).arg((gone % 3600) / 60, 2, 10, QChar('0'));
        side1 = QString("%1").arg(gone % 60, 2, 10, QChar('0'));
        side2 = QStringLiteral("so far");
        foot = QStringLiteral("no time limit");
    }

    const QFont titleFont = display(qRound(17 * k), QFont::Bold);
    const QFont clockFont = display(qRound(50 * k), QFont::Light);
    const QFont sideFont = sans(qRound(12 * k));
    const QFontMetricsF cfm(clockFont), sfm(sideFont);

    qreal cell = 0;
    for (QChar ch = '0'; ch <= '9'; ch = QChar(ch.unicode() + 1))
        cell = qMax(cell, cfm.horizontalAdvance(ch));
    qreal clockW = 0;
    for (QChar ch : clock)
        clockW += ch == ':' ? cfm.horizontalAdvance(':') + cell * 0.05 : cell;
    const qreal sideW = qMax(sfm.horizontalAdvance(side1), sfm.horizontalAdvance(side2));
    const qreal gap = side1.isEmpty() ? 0 : 12 * k;
    const qreal groupW = clockW + gap + sideW;
    const qreal gx = c.x() - groupW / 2;

    p.setFont(titleFont);
    p.setPen(m_dormant ? Color::faint : Color::text);
    p.drawText(QRectF(gx - 40, textTop, groupW + 80, 22 * k), Qt::AlignCenter,
               QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, int(groupW + 80)));

    const qreal clockMid = textTop + 58 * k;
    drawDigits(p, clock, QPointF(gx + clockW / 2, clockMid), clockFont, m_dormant ? Color::faint : Color::text);

    if (!side1.isEmpty()) {
        // два рядки, вирівняні по верху й низу великих цифр
        const qreal top = clockMid - cfm.capHeight() / 2;
        const qreal bottom = clockMid + cfm.capHeight() / 2;
        p.setFont(sideFont);
        p.setPen(m_active ? Color::accent : Color::textSoft);
        p.drawText(QPointF(gx + clockW + gap, top + sfm.capHeight()), side1);
        p.setPen(Color::muted);
        p.drawText(QPointF(gx + clockW + gap, bottom), side2);
    }

    if (!foot.isEmpty()) {
        p.setFont(sans(qRound(13 * k)));
        p.setPen(m_strict ? Color::textSoft : Color::muted);
        p.drawText(QRectF(gx - 60, textTop + 92 * k, groupW + 120, 18 * k), Qt::AlignCenter, foot);
    }
}
