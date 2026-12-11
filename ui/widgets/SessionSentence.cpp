#include "SessionSentence.h"

#include <QDateTime>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>

#include "theme/Theme.h"

using namespace Theme;

namespace {

const int kFontPx = 22;
const qreal kLine = 40;

QString durationText(int minutes)
{
    if (minutes <= 0)
        return QStringLiteral("as long as I need");
    if (minutes < 60)
        return QString("%1 min").arg(minutes);
    if (minutes % 60 == 0)
        return minutes == 60 ? QStringLiteral("an hour") : QString("%1 hours").arg(minutes / 60);
    return QString("%1 h %2 min").arg(minutes / 60).arg(minutes % 60);
}

} // namespace

SessionSentence::SessionSentence(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
    // «until 00:18» має йти в ногу з годинником
    m_clock.setInterval(15 * 1000);
    connect(&m_clock, &QTimer::timeout, this, qOverload<>(&QWidget::update));
    m_clock.start();
}

void SessionSentence::setProfiles(const QList<QPair<int, QString>> &profiles)
{
    m_profiles = profiles;
    update();
}

void SessionSentence::setProfile(int id)
{
    m_profileId = id;
    updateGeometry();
    update();
}

QList<SessionSentence::Piece> SessionSentence::pieces() const
{
    QString name;
    for (const auto &p : m_profiles)
        if (p.first == m_profileId)
            name = p.second;
    if (name.isEmpty())
        name = QStringLiteral("a space");

    QList<Piece> list;
    list << Piece{ name, ProfileToken } << Piece{ "for", Plain };
    if (m_minutes > 0) {
        list << Piece{ durationText(m_minutes) + ",", DurationToken };
        const QTime end = QTime::currentTime().addSecs(m_minutes * 60);
        list << Piece{ "until", Plain } << Piece{ end.toString("HH:mm") + ".", Plain };
        list << Piece{ {}, Plain, true };
        list << Piece{ m_locked ? "No way out until then." : "You can stop early.", LockToken };
    } else {
        list << Piece{ durationText(m_minutes) + ".", DurationToken };
        list << Piece{ {}, Plain, true };
        list << Piece{ "You can stop whenever.", Plain };
    }
    return list;
}

QList<SessionSentence::Placed> SessionSentence::layout(int width) const
{
    const QFont f = display(kFontPx, QFont::Normal);
    const QFontMetricsF fm(f);
    const qreal space = fm.horizontalAdvance(' ');
    QList<Placed> out;
    qreal x = 0, y = 0;
    for (const Piece &p : pieces()) {
        if (p.lineBreak) {
            x = 0;
            y += kLine;
            continue;
        }
        const qreal w = fm.horizontalAdvance(p.text);
        if (x > 0 && x + w > width) {
            x = 0;
            y += kLine;
        }
        out << Placed{ QRectF(x, y, w, kLine), p.kind, p.text };
        x += w + space;
    }
    return out;
}

int SessionSentence::heightForWidth(int width) const
{
    const QList<Placed> placed = layout(width);
    return placed.isEmpty() ? int(kLine) : int(placed.last().rect.bottom()) + 4;
}

void SessionSentence::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QFont f = display(kFontPx, QFont::Normal);
    p.setFont(f);
    const QFontMetricsF fm(f);
    const bool enabled = isEnabled();

    for (const Placed &pl : layout(width())) {
        const qreal baseline = pl.rect.top() + kLine / 2 + fm.capHeight() / 2;
        if (pl.kind == Plain) {
            p.setPen(enabled ? Color::muted : Color::faint);
            p.drawText(QPointF(pl.rect.left(), baseline), pl.text);
            continue;
        }
        const bool hover = enabled && pl.kind == m_hover;
        p.setPen(!enabled ? Color::faint : hover ? Color::accentBright : Color::text);
        p.drawText(QPointF(pl.rect.left(), baseline), pl.text);

        // пунктир під клікабельним словом; під курсором — суцільна лінія
        const qreal w = fm.horizontalAdvance(pl.text.endsWith(',') || pl.text.endsWith('.') ? pl.text.chopped(1) : pl.text);
        QPen line(hover ? Color::accentBright : withAlpha(Color::accent, enabled ? 150 : 50), 1);
        if (!hover)
            line.setDashPattern({ 1.5, 3 });
        p.setPen(line);
        p.drawLine(QPointF(pl.rect.left(), baseline + 6), QPointF(pl.rect.left() + w, baseline + 6));
    }
}

void SessionSentence::mouseMoveEvent(QMouseEvent *event)
{
    int hover = -1;
    for (const Placed &pl : layout(width()))
        if (pl.kind != Plain && pl.rect.contains(event->position()))
            hover = pl.kind;
    setCursor(hover >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (hover != m_hover) {
        m_hover = hover;
        update();
    }
}

void SessionSentence::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}

void SessionSentence::mousePressEvent(QMouseEvent *event)
{
    for (const Placed &pl : layout(width())) {
        if (pl.kind == Plain || !pl.rect.contains(event->position()))
            continue;
        const QPoint below = mapToGlobal(QPoint(int(pl.rect.left()), int(pl.rect.bottom())));
        switch (pl.kind) {
        case ProfileToken: openProfileMenu(below); break;
        case DurationToken: openDurationMenu(below); break;
        case LockToken:
            m_locked = !m_locked;
            update();
            break;
        default: break;
        }
        return;
    }
}

void SessionSentence::openProfileMenu(const QPoint &at)
{
    QMenu menu(this);
    for (const auto &p : std::as_const(m_profiles)) {
        QAction *a = menu.addAction(p.second);
        a->setCheckable(true);
        a->setChecked(p.first == m_profileId);
        a->setData(p.first);
    }
    if (QAction *chosen = menu.exec(at)) {
        setProfile(chosen->data().toInt());
        emit profileChosen(m_profileId);
    }
}

void SessionSentence::openDurationMenu(const QPoint &at)
{
    QMenu menu(this);
    for (int m : { 25, 50, 90, 120, 180, 0 }) {
        QAction *a = menu.addAction(m > 0 ? durationText(m) : QStringLiteral("No limit"));
        a->setCheckable(true);
        a->setChecked(m == m_minutes);
        a->setData(m);
    }
    if (QAction *chosen = menu.exec(at)) {
        m_minutes = chosen->data().toInt();
        updateGeometry();
        update();
    }
}
