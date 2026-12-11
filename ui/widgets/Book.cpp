#include "Book.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QTime>
#include <QtMath>

#include "theme/Theme.h"

using namespace Theme;

namespace {

const int kRail = 230;      // ширина колонки з сузір'ям
const int kFirstStar = 190;
const int kStarStep = 92;
// легкий зигзаг, щоб зорі не стояли по лінійці
const qreal kStarX[] = { 62, 84, 58, 90 };

} // namespace

// ---------- Spread ----------

Spread::Spread(int, const QString &, QWidget *parent)
    : QWidget(parent)
{
    auto *columns = m_columns = new QHBoxLayout(this);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(80);

    auto *leftHost = new QWidget(this);
    auto *rightHost = new QWidget(this);
    m_left = new QVBoxLayout(leftHost);
    m_right = new QVBoxLayout(rightHost);
    for (QVBoxLayout *l : { m_left, m_right }) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(0);
    }
    columns->addWidget(leftHost, 1);
    columns->addWidget(rightHost, 1);
}

void Spread::setStretch(int left, int right)
{
    m_columns->setStretch(0, left);
    m_columns->setStretch(1, right);
}

// ---------- Desk ----------

Desk::Desk(QWidget *parent)
    : QWidget(parent)
    , m_stack(new QStackedWidget(this))
    , m_items{ "Now", "Spaces", "Schedule", "Stats" }
{
    setMouseTracking(true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(kRail + 20, 96, 64, 48);
    layout->addWidget(m_stack);

    m_comet.setDuration(520);
    m_comet.setEasingCurve(QEasingCurve::OutCubic);
    m_comet.setStartValue(0.0);
    m_comet.setEndValue(1.0);
    connect(&m_comet, &QVariantAnimation::valueChanged, this, [this] { update(0, 0, kRail, height()); });
}

QPointF Desk::starPos(int index) const
{
    return { kStarX[index % 4], qreal(kFirstStar + index * kStarStep) };
}

QRectF Desk::hitRect(int index) const
{
    const QPointF s = starPos(index);
    return { 30, s.y() - 26, kRail - 40, 52 };
}

int Desk::itemAt(const QPoint &pos) const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (hitRect(i).contains(pos))
            return i;
    return -1;
}

QPointF Desk::cometPos(qreal t) const
{
    // рух уздовж ламаної між зорями
    const qreal from = m_previous, to = m_current;
    const qreal along = from + (to - from) * t;
    const int seg = qBound(0, int(qFloor(qMin(along, qreal(m_items.size() - 1) - 0.0001))), m_items.size() - 2);
    const qreal f = along - seg;
    const QPointF a = starPos(seg), b = starPos(seg + 1);
    return a + (b - a) * f;
}

void Desk::setCurrent(int index)
{
    if (index == m_current)
        return;
    m_previous = m_current;
    m_current = index;
    m_comet.stop();
    m_comet.start();
    update();
}

void Desk::setTabsEnabled(bool enabled)
{
    m_enabled = enabled;
    update();
}

void Desk::setOnline(bool online)
{
    m_online = online;
    update();
}

void Desk::setSession(const QString &name, const QString &time, qreal progress, bool strict)
{
    m_session = name;
    m_sessionTime = time;
    m_sessionProgress = progress;
    m_sessionStrict = strict;
    update(width() - 560, 0, 560, 100);
}

void Desk::mouseMoveEvent(QMouseEvent *event)
{
    const int hover = itemAt(event->position().toPoint());
    setCursor(hover >= 0 && m_enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (hover != m_hover) {
        m_hover = hover;
        update(0, 0, kRail, height());
    }
}

void Desk::leaveEvent(QEvent *)
{
    m_hover = -1;
    update(0, 0, kRail, height());
}

void Desk::mousePressEvent(QMouseEvent *event)
{
    const int index = itemAt(event->position().toPoint());
    if (index >= 0 && m_enabled)
        emit navigate(index);
}

void Desk::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    paintBackdrop(p, rect());

    // знак
    p.setFont([] {
        QFont f = display(15, QFont::Medium);
        f.setLetterSpacing(QFont::AbsoluteSpacing, 4);
        return f;
    }());
    p.setPen(Color::text);
    p.drawText(QPointF(48, 62), "stasis");
    p.setPen(Qt::NoPen);
    p.setBrush(Color::accent);
    p.drawEllipse(QPointF(48 + QFontMetricsF(p.font()).horizontalAdvance("stasis") + 4, 58), 2.2, 2.2);

    // лінії сузір'я
    QPen linePen(withAlpha(Color::text, 38), 1);
    p.setPen(linePen);
    for (int i = 0; i + 1 < m_items.size(); ++i)
        p.drawLine(starPos(i), starPos(i + 1));

    // зорі й підписи
    for (int i = 0; i < m_items.size(); ++i) {
        const QPointF s = starPos(i);
        const bool active = i == m_current;
        const bool hover = i == m_hover && m_enabled;

        if (active) {
            QRadialGradient halo(s, 26);
            halo.setColorAt(0, withAlpha(Color::accent, m_enabled ? 110 : 40));
            halo.setColorAt(1, withAlpha(Color::accent, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(halo);
            p.drawEllipse(s, 26, 26);
            // чотирипроменева зірка
            p.setPen(QPen(withAlpha(Color::accentBright, m_enabled ? 200 : 70), 1, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(s + QPointF(-11, 0), s + QPointF(11, 0));
            p.drawLine(s + QPointF(0, -11), s + QPointF(0, 11));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(active ? (m_enabled ? Color::accentBright : Color::muted)
                          : (hover ? Color::text : withAlpha(Color::text, m_enabled ? 150 : 60)));
        const qreal r = active ? 4.2 : (hover ? 3.2 : 2.4);
        p.drawEllipse(s, r, r);

        QFont f = caps(9);
        p.setFont(f);
        p.setPen(!m_enabled ? Color::faint : active ? Color::text : hover ? Color::textSoft : Color::muted);
        p.drawText(QRectF(s.x() + 22, s.y() - 10, kRail - s.x() - 22, 20), Qt::AlignLeft | Qt::AlignVCenter,
                   m_items[i]);
        // підказка скорочення з'являється, коли наводиш
        if (hover || active) {
            p.setFont(mono(10));
            p.setPen(active && !hover ? withAlpha(Color::muted, 150) : Color::muted);
            p.drawText(QRectF(s.x() + 22, s.y() - 26, 60, 14), Qt::AlignLeft | Qt::AlignVCenter,
                       QString("Ctrl %1").arg(i + 1));
        }
    }

    // комета під час переходу
    if (m_comet.state() == QAbstractAnimation::Running) {
        const qreal t = m_comet.currentValue().toReal();
        const QPointF head = cometPos(t);
        for (int k = 8; k >= 1; --k) {
            const QPointF tail = cometPos(qMax<qreal>(0, t - k * 0.035));
            p.setPen(Qt::NoPen);
            p.setBrush(withAlpha(Color::accentBright, 90 - k * 10));
            p.drawEllipse(tail, 2.6 - k * 0.22, 2.6 - k * 0.22);
        }
        QRadialGradient glow(head, 12);
        glow.setColorAt(0, withAlpha(Color::accentBright, 200));
        glow.setColorAt(1, withAlpha(Color::accentBright, 0));
        p.setBrush(glow);
        p.drawEllipse(head, 12, 12);
    }

    // стан служби внизу
    const qreal y = height() - 52;
    // маленьке сузір'я: працює — зорі світяться й з'єднані, зупинено — тьмяні й розірвані
    const QPointF stars[] = { { 49, y + 3 }, { 57, y - 3 }, { 66, y + 1 } };
    if (m_online) {
        p.setPen(QPen(withAlpha(Color::accent, 90), 1));
        p.drawLine(stars[0], stars[1]);
        p.drawLine(stars[1], stars[2]);
    }
    for (int i = 0; i < 3; ++i) {
        p.setPen(Qt::NoPen);
        if (m_online && i == 1) {
            QRadialGradient glow(stars[i], 6);
            glow.setColorAt(0, withAlpha(Color::accentBright, 110));
            glow.setColorAt(1, withAlpha(Color::accentBright, 0));
            p.setBrush(glow);
            p.drawEllipse(stars[i], 6, 6);
        }
        p.setBrush(m_online ? Color::accentBright : withAlpha(Color::danger, i == 1 ? 200 : 90));
        p.drawEllipse(stars[i], i == 1 ? 1.8 : 1.3, i == 1 ? 1.8 : 1.3);
    }
    p.setFont(sans(13));
    p.setPen(m_online ? Color::faint : Color::danger);
    p.drawText(QRectF(78, y - 10, kRail - 82, 20), Qt::AlignLeft | Qt::AlignVCenter,
               m_online ? "Service running" : "Service stopped");

    // поточна сесія праворуч угорі: кільце-прогрес, назва, час
    if (!m_session.isEmpty()) {
        const QFont nameFont = caps(8);
        const QFont timeFont = display(18, QFont::Light);
        const qreal timeW = QFontMetricsF(timeFont).horizontalAdvance(m_sessionTime);
        const qreal nameW = QFontMetricsF(nameFont).horizontalAdvance(m_session.toUpper()) + 4;
        const qreal right = width() - 64;
        const qreal y = 62;
        p.setFont(timeFont);
        p.setPen(Color::text);
        p.drawText(QPointF(right - timeW, y), m_sessionTime);
        p.setFont(nameFont);
        p.setPen(Color::muted);
        p.drawText(QPointF(right - timeW - 16 - nameW, y - 2), m_session);

        const QPointF rc(right - timeW - 16 - nameW - 20, y - 6);
        p.setPen(QPen(withAlpha(Color::text, 40), 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(rc, 8, 8);
        const QRectF ring(rc.x() - 8, rc.y() - 8, 16, 16);
        if (m_sessionProgress >= 0) {
            p.setPen(QPen(Color::accent, 2, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(ring, 90 * 16, -int((1 - m_sessionProgress) * 360 * 16));
        } else {
            p.setPen(QPen(Color::accent, 2, Qt::SolidLine, Qt::RoundCap));
            const int spin = int(QTime::currentTime().second() * 6);
            p.drawArc(ring, (90 - spin) * 16, -60 * 16);
        }
        if (m_sessionStrict) {
            p.setPen(Qt::NoPen);
            p.setBrush(Color::accent);
            p.drawRoundedRect(QRectF(rc.x() - 2.5, rc.y() - 1.5, 5, 4), 1, 1);
            p.setPen(QPen(Color::accent, 1));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(rc.x() - 1.8, rc.y() - 4.5, 3.6, 4.5), 0, 180 * 16);
        }
    }
}
