#include "AppShelf.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "apps/AppCatalog.h"
#include "pages/AppPickerDialog.h"
#include "theme/Theme.h"

using namespace Theme;

namespace {
const int kTileW = 84;
const int kTileH = 88;
const int kGap = 8;
const int kIcon = 40;

QPixmap asleepPixmap(const QPixmap &source)
{
    // знебарвлюємо, зберігаючи прозорість
    QImage img = source.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        auto *row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int g = qGray(row[x]);
            row[x] = qRgba(g, g, g, qAlpha(row[x]) * 3 / 5);
        }
    }
    QPixmap pm = QPixmap::fromImage(img);
    pm.setDevicePixelRatio(source.devicePixelRatio());
    return pm;
}
}

AppShelf::AppShelf(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
}

void AppShelf::setApps(const QStringList &exes)
{
    m_apps = exes;
    updateGeometry();
    update();
}

void AppShelf::setEditable(bool editable)
{
    m_editable = editable;
    updateGeometry();
    update();
}

void AppShelf::setAsleep(bool asleep)
{
    m_asleep = asleep;
    update();
}

int AppShelf::count() const
{
    return m_apps.size() + (m_editable ? 1 : 0);
}

int AppShelf::columns(int width) const
{
    return qMax(1, (width + kGap) / (kTileW + kGap));
}

int AppShelf::heightForWidth(int width) const
{
    const int n = qMax(1, count());
    const int rows = (n + columns(width) - 1) / columns(width);
    return rows * kTileH + (rows - 1) * kGap;
}

QSize AppShelf::sizeHint() const
{
    return { 4 * (kTileW + kGap), heightForWidth(4 * (kTileW + kGap)) };
}

QRect AppShelf::tileRect(int index) const
{
    const int cols = columns(width());
    return { (index % cols) * (kTileW + kGap), (index / cols) * (kTileH + kGap), kTileW, kTileH };
}

QRect AppShelf::removeRect(int index) const
{
    const QRect t = tileRect(index);
    return { t.right() - 22, t.top() + 4, 18, 18 };
}

void AppShelf::mouseMoveEvent(QMouseEvent *event)
{
    int hover = -1;
    for (int i = 0; i < count(); ++i)
        if (tileRect(i).contains(event->position().toPoint()))
            hover = i;
    const bool onRemove = hover >= 0 && hover < m_apps.size() && removeRect(hover).contains(event->position().toPoint());
    const bool clickable = m_editable && isEnabled() && (hover == m_apps.size() || onRemove);
    setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    if (hover != m_hover || onRemove != m_hoverRemove) {
        m_hover = hover;
        m_hoverRemove = onRemove;
        update();
    }
    if (hover >= 0 && hover < m_apps.size())
        setToolTip(m_apps[hover]);
}

void AppShelf::leaveEvent(QEvent *)
{
    m_hover = -1;
    m_hoverRemove = false;
    update();
}

void AppShelf::mousePressEvent(QMouseEvent *event)
{
    if (!m_editable || !isEnabled())
        return;
    const QPoint pos = event->position().toPoint();
    if (m_editable && tileRect(m_apps.size()).contains(pos)) {
        addApps();
        return;
    }
    for (int i = 0; i < m_apps.size(); ++i) {
        if (removeRect(i).contains(pos)) {
            m_apps.removeAt(i);
            m_hover = -1;
            updateGeometry();
            update();
            emit changed();
            return;
        }
    }
}

void AppShelf::addApps()
{
    AppPickerDialog picker(m_apps, window());
    if (picker.exec() != QDialog::Accepted)
        return;
    for (const QString &exe : picker.selected())
        if (!m_apps.contains(exe, Qt::CaseInsensitive))
            m_apps << exe;
    updateGeometry();
    update();
    emit changed();
}

void AppShelf::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const bool enabled = isEnabled();
    AppCatalog &catalog = AppCatalog::instance();

    for (int i = 0; i < m_apps.size(); ++i) {
        const QRect t = tileRect(i);
        const bool hover = i == m_hover && enabled;
        if (hover) {
            p.setPen(Qt::NoPen);
            p.setBrush(withAlpha(Color::text, 8));
            p.drawRoundedRect(t, 12, 12);
        }

        const QRect iconRect(t.center().x() - kIcon / 2, t.top() + 12, kIcon, kIcon);
        const QIcon icon = catalog.icon(m_apps[i]);
        if (!icon.isNull()) {
            QPixmap pm = icon.pixmap(QSize(kIcon, kIcon), devicePixelRatioF());
            if (m_asleep || !enabled)
                pm = asleepPixmap(pm);
            p.drawPixmap(iconRect, pm);
        } else {
            // заглушка: кружечок із першою літерою
            const QColor c = profileColor(int(qHash(m_apps[i].toLower()) % 6));
            p.setPen(QPen(withAlpha(c, m_asleep ? 90 : 170), 1));
            p.setBrush(withAlpha(c, m_asleep ? 14 : 30));
            p.drawRoundedRect(iconRect.adjusted(2, 2, -2, -2), 11, 11);
            p.setFont(display(15, QFont::Medium));
            p.setPen(m_asleep ? Color::muted : Color::text);
            p.drawText(iconRect, Qt::AlignCenter, monogram(AppCatalog::baseName(m_apps[i])));
        }

        if (m_asleep) {
            // місяць-серпик: «спить»
            const QPointF mc(iconRect.right() - 2, iconRect.bottom() - 2);
            QPainterPath moon;
            moon.addEllipse(mc, 7.5, 7.5);
            QPainterPath bite;
            bite.addEllipse(mc + QPointF(3.6, -2.8), 6.5, 6.5);
            p.setPen(Qt::NoPen);
            p.setBrush(Color::bg);
            p.drawEllipse(mc, 9.5, 9.5);
            p.setBrush(Color::accentBright);
            p.drawPath(moon.subtracted(bite));
        }

        p.setFont(sans(12));
        p.setPen(m_asleep ? Color::muted : Color::textSoft);
        const QString name = catalog.displayName(m_apps[i]);
        p.drawText(QRect(t.left() + 4, iconRect.bottom() + 8, t.width() - 8, 18), Qt::AlignHCenter | Qt::AlignTop,
                   p.fontMetrics().elidedText(name, Qt::ElideRight, t.width() - 8));

        if (hover && m_editable) {
            const QRect r = removeRect(i);
            p.setPen(Qt::NoPen);
            p.setBrush(m_hoverRemove ? Color::danger : withAlpha(Color::text, 40));
            p.drawEllipse(r);
            p.setPen(QPen(m_hoverRemove ? Color::bg : Color::text, 1.4, Qt::SolidLine, Qt::RoundCap));
            const QPointF c = QRectF(r).center();
            p.drawLine(c + QPointF(-3.5, -3.5), c + QPointF(3.5, 3.5));
            p.drawLine(c + QPointF(3.5, -3.5), c + QPointF(-3.5, 3.5));
        }
    }

    if (m_editable) {
        const QRect t = tileRect(m_apps.size());
        const bool hover = m_hover == m_apps.size() && enabled;
        QPen dashed(withAlpha(Color::text, hover ? 110 : 45), 1, Qt::DashLine);
        dashed.setDashPattern({ 3, 3 });
        p.setPen(dashed);
        p.setBrush(hover ? QBrush(withAlpha(Color::accent, 14)) : QBrush(Qt::NoBrush));
        p.drawRoundedRect(QRectF(t).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        const QPointF c(t.center().x() + 0.5, t.top() + 12 + kIcon / 2.0);
        p.setPen(QPen(enabled ? (hover ? Color::accentBright : Color::textSoft) : Color::faint, 1.6, Qt::SolidLine,
                      Qt::RoundCap));
        p.drawLine(c + QPointF(-8, 0), c + QPointF(8, 0));
        p.drawLine(c + QPointF(0, -8), c + QPointF(0, 8));
        p.setFont(sans(12));
        p.setPen(enabled ? Color::muted : Color::faint);
        p.drawText(QRect(t.left(), t.top() + 12 + kIcon + 8, t.width(), 18), Qt::AlignHCenter | Qt::AlignTop, "Add app");
    }
}
