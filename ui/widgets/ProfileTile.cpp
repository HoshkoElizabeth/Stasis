#include "ProfileTile.h"

#include <QPainter>
#include <QPainterPath>

#include "theme/Theme.h"

using namespace Theme;

QString profileSummary(const Profile &profile)
{
    const int sites = profile.blockedDomains.size();
    const int apps = profile.frozenProcesses.size();
    if (sites == 0 && apps == 0)
        return QStringLiteral("empty");
    QStringList parts;
    if (sites)
        parts << plural(sites, "site", "sites");
    if (apps)
        parts << plural(apps, "app", "apps");
    return parts.join(QString::fromUtf8(" · "));
}

ProfileTile::ProfileTile(const Profile &profile, QWidget *parent)
    : QAbstractButton(parent)
    , m_profile(profile)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(56);
    setToolTip(profile.blockedDomains.mid(0, 8).join(", "));
}

void ProfileTile::setLive(bool live)
{
    m_live = live;
    update();
}

void ProfileTile::enterEvent(QEnterEvent *)
{
    m_hover = true;
    update();
}

void ProfileTile::leaveEvent(QEvent *)
{
    m_hover = false;
    update();
}

void ProfileTile::paintEvent(QPaintEvent *)
{
    // середовище як планета: куля з нахиленим кільцем, без підкладок
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool on = isChecked();
    const QColor accent = profileColor(m_profile.id);
    const QRectF r = rect();

    const QPointF c(22, r.center().y());
    // задня половина кільця, куля, передня половина кільця
    p.save();
    p.translate(c);
    p.rotate(-18);
    const qreal ringW = on ? 13 : 10.5, ringH = on ? 4 : 3.2;
    const QRectF ring(-ringW, -ringH, ringW * 2, ringH * 2);
    QPen ringPen(withAlpha(accent, on ? 220 : (m_hover ? 170 : 120)), 1.1);
    p.setPen(ringPen);
    p.setBrush(Qt::NoBrush);
    p.drawArc(ring, 0, 180 * 16);
    p.restore();

    QRadialGradient ball(c + QPointF(-1.5, -1.5), on ? 7 : 5.5);
    ball.setColorAt(0, accent.lighter(135));
    ball.setColorAt(1, on || m_hover ? accent : accent.darker(150));
    p.setPen(Qt::NoPen);
    p.setBrush(ball);
    p.drawEllipse(c, on ? 5.5 : 4.2, on ? 5.5 : 4.2);

    p.save();
    p.translate(c);
    p.rotate(-18);
    p.setPen(ringPen);
    p.drawArc(ring, 180 * 16, 180 * 16);
    p.restore();

    const QString summary = profileSummary(m_profile);
    const QFont nameFont = display(on ? 17 : 16, on ? QFont::Bold : QFont::Normal);
    const QFont metaFont = sans(13);
    const qreal liveW = m_live ? 58 : 0;
    const qreal metaW = QFontMetricsF(metaFont).horizontalAdvance(summary);
    const qreal nameX = 48;
    const qreal nameMax = r.width() - nameX - metaW - liveW - 32;
    const qreal baseline = r.center().y() + 5;

    p.setFont(nameFont);
    p.setPen(on ? Color::text : (m_hover ? Color::text : Color::textSoft));
    p.drawText(QPointF(nameX, baseline), QFontMetrics(nameFont).elidedText(m_profile.name, Qt::ElideRight, int(nameMax)));

    p.setFont(metaFont);
    p.setPen(on ? Color::textSoft : Color::muted);
    p.drawText(QPointF(r.width() - metaW - liveW - 4, baseline), summary);


    if (m_live) {
        const QRectF tag(r.width() - liveW + 8, r.center().y() - 10, liveW - 8, 20);
        p.setPen(Qt::NoPen);
        p.setBrush(Color::accentBright);
        p.drawEllipse(QPointF(tag.left() + 4, tag.center().y()), 2.2, 2.2);
        p.setFont(caps(7));
        p.setPen(Color::accentBright);
        p.drawText(tag.adjusted(12, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, "On");
    }
}
