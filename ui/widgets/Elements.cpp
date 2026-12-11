#include "Elements.h"

#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QVBoxLayout>

#include "theme/Theme.h"

using namespace Theme;

// ---------- Card ----------

Card::Card(QWidget *parent)
    : QFrame(parent)
{
    setAttribute(Qt::WA_StyledBackground, false);
    setContentsMargins(0, 0, 0, 0);
}

void Card::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QLinearGradient fill(r.topLeft(), r.bottomLeft());
    fill.setColorAt(0, withAlpha(Color::surface, 225));
    fill.setColorAt(1, withAlpha(Color::bgDeep, 225));
    QPainterPath path;
    path.addRoundedRect(r, 14, 14);
    p.fillPath(path, fill);
    p.setPen(QPen(withAlpha(Color::text, 22), 1));
    p.drawPath(path);

    if (!m_marks)
        return;
    // золоті засічки в кутах, як на старих етикетках
    p.setPen(QPen(withAlpha(Color::accent, 120), 1));
    const qreal inset = 8, len = 10;
    const QRectF in = r.adjusted(inset, inset, -inset, -inset);
    auto corner = [&](QPointF c, qreal dx, qreal dy) {
        p.drawLine(c, c + QPointF(dx * len, 0));
        p.drawLine(c, c + QPointF(0, dy * len));
    };
    corner(in.topLeft(), 1, 1);
    corner(in.topRight(), -1, 1);
    corner(in.bottomLeft(), 1, -1);
    corner(in.bottomRight(), -1, -1);
}

// ---------- Ornament ----------

Ornament::Ornament(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(14);
}

void Ornament::paintEvent(QPaintEvent *)
{

}

// ---------- PageHeader ----------

PageHeader::PageHeader(int number, const QString &title, const QString &subtitle, QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(16);

    auto *text = new QVBoxLayout;
    text->setSpacing(6);
    Q_UNUSED(number);
    auto *heading = label(title, display(40, QFont::Bold), Color::text);
    m_subtitle = label(subtitle, sans(15), Color::muted);
    m_subtitle->setVisible(!subtitle.isEmpty());
    text->addWidget(heading);
    text->addWidget(m_subtitle);

    outer->addLayout(text, 1);
    m_actions = new QHBoxLayout;
    m_actions->setSpacing(10);
    outer->addLayout(m_actions);
    outer->setAlignment(m_actions, Qt::AlignBottom);
}

void PageHeader::setSubtitle(const QString &text)
{
    m_subtitle->setText(text);
    m_subtitle->setVisible(!text.isEmpty());
}

void PageHeader::addAction(QWidget *widget)
{
    m_actions->addWidget(widget);
}

// ---------- LedgerRow ----------

LedgerRow::LedgerRow(const QString &label, const QString &value, QWidget *parent)
    : QWidget(parent)
    , m_label(label)
    , m_value(value)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void LedgerRow::setLabel(const QString &label)
{
    m_label = label;
    update();
}

void LedgerRow::setValue(const QString &value)
{
    m_value = value;
    updateGeometry();
    update();
}

QSize LedgerRow::sizeHint() const
{
    return { 320, 34 };
}

void LedgerRow::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QFont lf = sans(14), vf = display(14, QFont::Normal);
    const QFontMetrics lm(lf), vm(vf);
    const int baseline = height() - 11;

    p.setFont(lf);
    p.setPen(Color::textSoft);
    p.drawText(0, baseline, m_label);

    p.setFont(vf);
    p.setPen(Color::text);
    const int valueWidth = vm.horizontalAdvance(m_value);
    p.drawText(width() - valueWidth, baseline, m_value);


}

// ---------- Toggle ----------

namespace {

// освітлена частина диска: f = 1 повний, 0 — новий; світло праворуч
QPainterPath moonLit(const QPointF &c, qreal r, qreal f)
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
    path.moveTo(c.x(), c.y() - r);
    path.arcTo(disc, 90, -180);
    path.arcTo(QRectF(c.x() - rx, c.y() - r, 2 * rx, 2 * r), 270, f > 0.5 ? -180 : 180);
    path.closeSubpath();
    return path;
}

void drawStar(QPainter &p, const QPointF &c, qreal size, const QColor &color)
{
    QRadialGradient glow(c, size * 3);
    glow.setColorAt(0, withAlpha(color, 110));
    glow.setColorAt(1, withAlpha(color, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(c, size * 3, size * 3);
    p.setBrush(color);
    p.drawEllipse(c, size, size);
}

} // namespace

Toggle::Toggle(const QString &text, QWidget *parent)
    : QAbstractButton(parent)
{
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFont(sans(14));
    m_anim.setDuration(420);
    m_anim.setEasingCurve(QEasingCurve::InOutCubic);
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_phase = v.toReal();
        update();
    });
    connect(this, &QAbstractButton::toggled, this, [this](bool on) {
        // перший показ — без анімації
        if (!isVisible()) {
            m_phase = on ? 1 : 0;
            update();
            return;
        }
        m_anim.stop();
        m_anim.setStartValue(m_phase);
        m_anim.setEndValue(on ? 1.0 : 0.0);
        m_anim.start();
    });
}

QSize Toggle::sizeHint() const
{
    const int textW = text().isEmpty() ? 0 : fontMetrics().horizontalAdvance(text()) + 12;
    return { 26 + textW + 2, 30 };
}

void Toggle::enterEvent(QEnterEvent *)
{
    m_hover = true;
    update();
}

void Toggle::leaveEvent(QEvent *)
{
    m_hover = false;
    update();
}

void Toggle::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool enabled = isEnabled();
    const QPointF c(13, height() / 2.0);
    const qreal r = 7.5;
    const QColor moon = enabled ? Color::text : Color::faint;

    if (m_phase > 0.5 && enabled) {
        const qreal gr = qMin(12.5, height() / 2.0);
        QRadialGradient glow(c, gr);
        glow.setColorAt(0, withAlpha(Color::accentBright, int(80 * (m_phase - 0.5) * 2)));
        glow.setColorAt(1, withAlpha(Color::accentBright, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(c, gr, gr);
    }
    p.setPen(QPen(withAlpha(moon, m_hover && enabled ? 230 : 150), 1.1));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, r, r);
    const QPainterPath lit = moonLit(c, r, m_phase);
    if (!lit.isEmpty()) {
        p.setPen(Qt::NoPen);
        p.setBrush(moon);
        p.drawPath(lit);
    }

    if (!text().isEmpty()) {
        p.setFont(font());
        p.setPen(!enabled ? Color::faint : isChecked() ? Color::text : Color::textSoft);
        p.drawText(QRectF(28, 0, width() - 28, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
    }
}

// ---------- LinkButton ----------

LinkButton::LinkButton(const QString &text, const QString &variant, QWidget *parent)
    : QPushButton(text, parent)
    , m_variant(variant)
{
    setCursor(Qt::PointingHandCursor);
    setFont(variant == "primary" ? sans(15, QFont::Medium) : sans(14));
    setFlat(true);
    m_anim.setDuration(260);
    m_anim.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_hover = v.toReal();
        update();
    });
}

QSize LinkButton::sizeHint() const
{
    const int arrow = m_variant == "primary" ? 30 : 0;
    return { fontMetrics().horizontalAdvance(text()) + arrow + 18, 36 };
}

void LinkButton::enterEvent(QEnterEvent *e)
{
    QPushButton::enterEvent(e);
    m_anim.stop();
    m_anim.setStartValue(m_hover);
    m_anim.setEndValue(1.0);
    m_anim.start();
}

void LinkButton::leaveEvent(QEvent *e)
{
    QPushButton::leaveEvent(e);
    m_anim.stop();
    m_anim.setStartValue(m_hover);
    m_anim.setEndValue(0.0);
    m_anim.start();
}

void LinkButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool enabled = isEnabled();
    const bool primary = m_variant == "primary";
    const bool danger = m_variant == "danger";
    const bool quiet = m_variant == "quiet";
    const qreal h = enabled ? m_hover : 0;

    QColor ink = primary ? Color::text : danger ? Color::danger : quiet ? Color::muted : Color::textSoft;
    if (h > 0 && !danger)
        ink = primary ? Color::accentBright : Color::text;
    if (!enabled)
        ink = Color::faint;
    if (isDown())
        ink = withAlpha(ink, 170);

    p.setFont(font());
    const QFontMetricsF fm(font());
    const qreal textW = fm.horizontalAdvance(text());
    const qreal baseline = height() / 2.0 + fm.capHeight() / 2.0 - 1;
    p.setPen(ink);
    p.drawText(QPointF(0, baseline), text());

    const qreal lineY = baseline + 8.5;
    if (primary) {
        // стрілка, що на наведенні трохи відлітає вправо
        const qreal ax = textW + 10 + 4 * h;
        const qreal ay = baseline - fm.capHeight() / 2.0;
        p.setPen(QPen(enabled ? (h > 0 ? Color::accentBright : Color::accent) : Color::faint, 1.4, Qt::SolidLine,
                      Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(ax, ay), QPointF(ax + 12, ay));
        p.drawLine(QPointF(ax + 12, ay), QPointF(ax + 7.5, ay - 4.5));
        p.drawLine(QPointF(ax + 12, ay), QPointF(ax + 7.5, ay + 4.5));
        // лінія на всю ширину і зірка на її кінці
        p.setPen(QPen(enabled ? withAlpha(Color::text, 200) : Color::faint, 1));
        const qreal end = textW + 2 + 12 * h;
        p.drawLine(QPointF(0, lineY), QPointF(end, lineY));
        if (enabled)
            drawStar(p, QPointF(end + 1, lineY), 2.1, h > 0 ? Color::accentBright : Color::accent);
    } else if (h > 0) {
        // підкреслення проростає зліва направо
        p.setPen(QPen(withAlpha(ink, 160), 1));
        p.drawLine(QPointF(0, lineY), QPointF(textW * h, lineY));
    }
}

// ---------- ChipButton ----------

ChipButton::ChipButton(const QString &text, bool compact, QWidget *parent)
    : QPushButton(text, parent)
    , m_compact(compact)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFont(sans(14));
    setFlat(true);
}

QSize ChipButton::sizeHint() const
{
    const int pad = m_compact ? 10 : 14;
    return { fontMetrics().horizontalAdvance(text()) + pad * 2, 40 };
}

void ChipButton::enterEvent(QEnterEvent *e)
{
    QPushButton::enterEvent(e);
    m_hover = true;
    update();
}

void ChipButton::leaveEvent(QEvent *e)
{
    QPushButton::leaveEvent(e);
    m_hover = false;
    update();
}

void ChipButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool on = isChecked();
    const bool enabled = isEnabled();
    const qreal lineY = height() - 1.5;

    // спільна тонка лінія (сусідні варіанти зливаються в одну доріжку)
    p.setPen(QPen(withAlpha(Color::text, 22), 1));
    p.drawLine(QPointF(0, lineY), QPointF(width(), lineY));

    const QColor ink = !enabled ? Color::faint : on ? Color::text : m_hover ? Color::textSoft : Color::muted;
    p.setFont(font());
    p.setPen(ink);
    p.drawText(QRectF(0, 8, width(), height() - 14), Qt::AlignCenter, text());

    if (on && enabled) {
        const qreal pad = m_compact ? 6 : 10;
        p.setPen(QPen(Color::accent, 1.5));
        p.drawLine(QPointF(pad, lineY), QPointF(width() - pad, lineY));
        drawStar(p, QPointF(width() / 2.0, 6), 2.0, Color::accentBright);
    } else if (m_hover && enabled) {
        p.setPen(Qt::NoPen);
        p.setBrush(withAlpha(Color::text, 60));
        p.drawEllipse(QPointF(width() / 2.0, 6), 1.4, 1.4);
    }
}

// ---------- Toast ----------

Toast::Toast(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
    parent->installEventFilter(this);
    m_hideTimer.setSingleShot(true);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] {
        auto *effect = new QGraphicsOpacityEffect(this);
        setGraphicsEffect(effect);
        auto *anim = new QPropertyAnimation(effect, "opacity", this);
        anim->setDuration(350);
        anim->setStartValue(1.0);
        anim->setEndValue(0.0);
        connect(anim, &QPropertyAnimation::finished, this, &QWidget::hide);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

void Toast::show(const QString &text, bool error)
{
    m_text = text;
    m_error = error;
    setGraphicsEffect(nullptr);
    reposition();
    QWidget::show();
    raise();
    update();
    m_hideTimer.start(error ? 5000 : 3200);
}

void Toast::reposition()
{
    const QFontMetrics fm(sans(14, QFont::Medium));
    const int w = qMin(parentWidget()->width() - 80, fm.horizontalAdvance(m_text) + 64);
    const int h = 46;
    setGeometry((parentWidget()->width() - w) / 2, parentWidget()->height() - h - 28, w, h);
}

bool Toast::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize && isVisible())
        reposition();
    return false;
}

void Toast::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(Qt::NoPen);
    p.setBrush(withAlpha(Color::surfaceHi, 240));
    p.drawRoundedRect(r, 6, 6);
    p.fillRect(QRectF(r.left(), r.bottom() - 1, r.width(), 1), m_error ? Color::danger : Color::accent);

    p.setPen(Qt::NoPen);
    p.setBrush(m_error ? Color::danger : Color::accent);
    p.drawEllipse(QPointF(r.left() + 22, r.center().y()), 3.5, 3.5);

    p.setFont(sans(14, QFont::Medium));
    p.setPen(Color::text);
    p.drawText(r.adjusted(36, 0, -18, 0), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetrics(p.font()).elidedText(m_text, Qt::ElideRight, int(r.width()) - 54));
}

// ---------- helpers ----------

QPushButton *makeButton(const QString &text, const QString &variant, QWidget *parent)
{
    if (variant == "chip" || variant == "day")
        return new ChipButton(text, variant == "day", parent);
    return new LinkButton(text, variant, parent);
}

// ---------- DropCap ----------
// зараз це просто вступний абзац з перенесенням слів (назва лишилась історична)

DropCap::DropCap(const QString &text, QWidget *parent)
    : QWidget(parent)
    , m_text(text)
{
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
}

void DropCap::setText(const QString &text)
{
    m_text = text;
    updateGeometry();
    update();
}

QSize DropCap::sizeHint() const
{
    return { 420, heightForWidth(420) };
}

int DropCap::heightForWidth(int w) const
{
    return layoutText(nullptr, w);
}

int DropCap::layoutText(QPainter *p, int w) const
{
    if (m_text.isEmpty())
        return 0;
    const QFont body = sans(16);
    const QFontMetrics bm(body);
    const int lineH = bm.lineSpacing() + 5;
    if (p) {
        p->setFont(body);
        p->setPen(Color::textSoft);
    }
    int line = 0;
    QString current;
    auto flush = [&] {
        if (p)
            p->drawText(QPoint(0, bm.ascent() + 4 + line * lineH), current);
        ++line;
        current.clear();
    };
    for (const QString &word : m_text.split(' ', Qt::SkipEmptyParts)) {
        const QString candidate = current.isEmpty() ? word : current + ' ' + word;
        if (!current.isEmpty() && bm.horizontalAdvance(candidate) > w)
            flush();
        current = current.isEmpty() ? word : current + ' ' + word;
    }
    if (!current.isEmpty())
        flush();
    return line * lineH + 8;
}

void DropCap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::TextAntialiasing);
    layoutText(&p, width());
}
