#include "Theme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QStyleFactory>
#include <QTransform>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#endif

namespace Theme {

namespace {

QString rgba(const QColor &c, qreal alpha)
{
    return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

QString styleSheet()
{
    using namespace Color;
    QString qss = R"(
QToolTip {
    background: @surfaceHi; color: @text; border: 1px solid @line;
    padding: 6px 9px; border-radius: 6px;
}
QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 4px 0 4px 0; }
QScrollBar:horizontal { background: transparent; height: 8px; margin: 0 4px 0 4px; }
QScrollBar::handle { background: @textA12; border-radius: 3px; }
QScrollBar::handle:vertical { min-height: 40px; }
QScrollBar::handle:horizontal { min-width: 40px; }
QScrollBar::handle:hover { background: @textA25; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

QPushButton {
    background: transparent; color: @text;
    border: 1px solid @textA18; border-radius: 19px;
    padding: 9px 22px; font-weight: 500; min-height: 20px;
}
QPushButton:hover { border-color: @textA45; background: @textA04; }
QPushButton:pressed { background: @textA08; }
QPushButton:disabled { color: @faint; border-color: @textA08; background: transparent; }

QPushButton[variant="primary"] {
    background: @text; color: #07080C; border: 1px solid @text; font-weight: 600;
}
QPushButton[variant="primary"]:hover { background: #FFFFFF; border-color: #FFFFFF; }
QPushButton[variant="primary"]:pressed { background: @textSoft; }
QPushButton[variant="primary"]:disabled { background: @surfaceHi; color: @faint; border-color: @surfaceHi; }

QPushButton[variant="danger"] { border-color: @dangerA45; color: @danger; }
QPushButton[variant="danger"]:hover { border-color: @danger; background: @dangerA08; }
QPushButton[variant="danger"]:disabled { color: @faint; border-color: @textA08; background: transparent; }

QPushButton[variant="quiet"] {
    border: none; color: @muted; padding: 6px 12px; border-radius: 15px; min-height: 18px;
}
QPushButton[variant="quiet"]:hover { color: @text; background: @textA06; }
QPushButton[variant="quiet"]:disabled { color: @faint; background: transparent; }

QPushButton[variant="chip"] {
    border: 1px solid @textA12; color: @textSoft;
    border-radius: 16px; padding: 6px 14px; font-weight: 500; min-height: 20px;
}
QPushButton[variant="chip"]:hover { border-color: @textA35; color: @text; background: transparent; }
QPushButton[variant="chip"]:checked { background: @accentA16; border-color: @accent; color: @accentBright; }
QPushButton[variant="chip"]:disabled { color: @faint; border-color: @textA06; }

QPushButton[variant="day"] {
    border: 1px solid @textA12; color: @textSoft;
    border-radius: 19px; padding: 0; min-width: 38px; max-width: 38px; min-height: 38px; max-height: 38px;
    font-weight: 500;
}
QPushButton[variant="day"]:hover { border-color: @textA35; background: transparent; }
QPushButton[variant="day"]:checked { background: @accent; border-color: @accentBright; color: #07080C; font-weight: 600; }

QLineEdit, QPlainTextEdit, QAbstractSpinBox {
    background: transparent; color: @text;
    border: none; border-bottom: 1px solid @textA18; border-radius: 0; padding: 8px 0;
    selection-background-color: @accent; selection-color: #07080C;
}
QLineEdit:hover, QPlainTextEdit:hover, QAbstractSpinBox:hover { border-bottom-color: @textA35; }
QLineEdit:focus, QPlainTextEdit:focus, QAbstractSpinBox:focus { border-bottom-color: @accent; }
QPlainTextEdit { padding: 6px 0; }
/* поле всередині QTimeEdit/QDateEdit не повинно отримувати відступи й лінію вдруге,
   інакше на Windows текст обрізається повністю */
QAbstractSpinBox QLineEdit { padding: 0; border: none; background: transparent; }
QAbstractSpinBox { min-height: 30px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { width: 0; height: 0; border: none; }

QMenu {
    background: @surfaceHi; color: @text; border: 1px solid @line; padding: 6px 0; border-radius: 8px;
}
QMenu::item { padding: 7px 28px 7px 16px; background: transparent; }
QMenu::item:selected { background: @textA06; color: @text; }
QMenu::item:checked { color: @accentBright; }
QMenu::indicator { width: 0; height: 0; }

QDialog { background: @bg; }
QMessageBox { background: @bg; }
)";
    QList<QPair<QString, QString>> vars;
    for (int a : { 3, 4, 6, 8, 10, 12, 18, 20, 25, 35, 45 })
        vars << qMakePair(QString("@textA%1").arg(a, 2, 10, QChar('0')), rgba(text, a / 100.0));
    vars << qMakePair(QString("@accentA16"), rgba(accent, 0.16)) << qMakePair(QString("@dangerA45"), rgba(danger, 0.45))
         << qMakePair(QString("@dangerA08"), rgba(danger, 0.08)) << qMakePair(QString("@accentBright"), accentBright.name())
         << qMakePair(QString("@accent"), accent.name()) << qMakePair(QString("@danger"), danger.name())
         << qMakePair(QString("@surfaceHi"), surfaceHi.name()) << qMakePair(QString("@textSoft"), textSoft.name())
         << qMakePair(QString("@text"), text.name()) << qMakePair(QString("@muted"), muted.name())
         << qMakePair(QString("@faint"), faint.name()) << qMakePair(QString("@line"), line.name())
         << qMakePair(QString("@bg"), bg.name());
    for (const auto &v : vars)
        qss.replace(v.first, v.second);
    return qss;
}

// зоряне небо: дрібні зорі різної яскравості, кілька трохи більших
QPixmap starfield(const QSize &size)
{
    QPixmap pm(size);
    pm.fill(Color::bg);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);

    // ледь помітна туманність у кутах
    QRadialGradient nebula(size.width() * 0.85, size.height() * 0.1, size.width() * 0.6);
    nebula.setColorAt(0, QColor(70, 80, 160, 20));
    nebula.setColorAt(1, QColor(70, 80, 160, 0));
    p.fillRect(pm.rect(), nebula);
    QRadialGradient nebula2(size.width() * 0.1, size.height() * 1.0, size.width() * 0.5);
    nebula2.setColorAt(0, QColor(120, 70, 150, 12));
    nebula2.setColorAt(1, QColor(120, 70, 150, 0));
    p.fillRect(pm.rect(), nebula2);

    // дрібний шум прибирає «сходинки» на градієнтах туманності
    {
        QImage noise(64, 64, QImage::Format_ARGB32_Premultiplied);
        QRandomGenerator n(7);
        for (int y = 0; y < noise.height(); ++y) {
            auto *row = reinterpret_cast<QRgb *>(noise.scanLine(y));
            for (int x = 0; x < noise.width(); ++x) {
                const int v = n.bounded(2) ? 255 : 0;
                row[x] = qPremultiply(qRgba(v, v, v, int(n.bounded(5))));
            }
        }
        p.drawTiledPixmap(pm.rect(), QPixmap::fromImage(noise));
    }

    QRandomGenerator rng(1977);  // фіксоване зерно: зорі не стрибають між запусками
    const int count = size.width() * size.height() / 3800;
    p.setPen(Qt::NoPen);
    QList<QPointF> bright;  // найяскравіші зорі — стануть головними зорями маленьких сузір'їв
    for (int i = 0; i < count; ++i) {
        const QPointF pt(rng.bounded(size.width()), rng.bounded(size.height()));
        const double roll = rng.generateDouble();
        const qreal r = roll > 0.985 ? 1.4 : (roll > 0.9 ? 0.9 : 0.55);
        const int alpha = int(40 + rng.bounded(140) * (r > 1 ? 1.0 : 0.7));
        const QColor c = rng.bounded(5) == 0 ? QColor(200, 210, 255, alpha) : QColor(255, 255, 255, alpha);
        p.setBrush(c);
        p.drawEllipse(pt, r, r);
        if (r > 1.2) {
            const bool underContent = (pt.x() > 230 && pt.x() < size.width() - 70 && pt.y() < size.height() - 190)
                                      || (pt.x() < 240 && pt.y() > 140 && pt.y() < 560);
            if (!underContent) {
                p.setBrush(QColor(200, 210, 255, 26));
                p.drawEllipse(pt, r * 4, r * 4);
                bright << pt;
            }
        }
    }

    // маленькі справжні сузір'я навколо яскравих зір (форми приблизні, без підписів)
    {
        struct Shape { QList<QPointF> stars; QList<QPair<int, int>> lines; };
        const QList<Shape> shapes = {
            // Ліра: Вега і паралелограм під нею
            { { { 0, 0 }, { 9, 17 }, { 21, 15 }, { 25, 33 }, { 13, 35 } }, { { 0, 1 }, { 0, 2 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 1 } } },
            // Дельфін: ромб і хвіст
            { { { 0, 0 }, { 10, -6 }, { 19, 0 }, { 9, 6 }, { -9, 15 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 0, 4 } } },
            // Північна Корона: незамкнена дуга
            { { { 0, 0 }, { 10, -8 }, { 22, -11 }, { 34, -9 }, { 44, -3 }, { 50, 6 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 } } },
            // Трикутник
            { { { 0, 0 }, { 32, -9 }, { 27, 11 } }, { { 0, 1 }, { 1, 2 }, { 2, 0 } } },
            // Стріла
            { { { 0, 0 }, { 15, -4 }, { 30, -8 }, { 38, -16 }, { 39, -3 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 2, 4 } } },
        };
        int n = 0;
        for (const QPointF &anchor : std::as_const(bright)) {
            if (anchor.x() < 60 || anchor.x() > size.width() - 80 || anchor.y() < 60 || anchor.y() > size.height() - 60)
                continue;
            // між колонкою навігації й правим краєм — тільки в нижній смузі, щоб не лізти під текст
            if (anchor.x() > 230 && anchor.x() < size.width() - 70 && anchor.y() < size.height() - 190)
                continue;
            if (anchor.x() < 240 && anchor.y() > 140 && anchor.y() < 560)
                continue;  // і не поверх сузір'я-навігації
            const Shape &shape = shapes[n++ % shapes.size()];
            const qreal scale = 0.9 + rng.generateDouble() * 0.5;
            const qreal turn = rng.bounded(360);
            QTransform tr;
            tr.translate(anchor.x(), anchor.y());
            tr.rotate(turn);
            tr.scale(scale, scale);
            p.setPen(QPen(QColor(200, 210, 255, 16), 1));
            for (const auto &l : shape.lines)
                p.drawLine(tr.map(shape.stars[l.first]), tr.map(shape.stars[l.second]));
            p.setPen(Qt::NoPen);
            for (int i = 1; i < shape.stars.size(); ++i) {
                p.setBrush(QColor(225, 230, 255, 110 + rng.bounded(60)));
                p.drawEllipse(tr.map(shape.stars[i]), 0.9, 0.9);
            }
        }
    }
    // Кассіопея: ледь помітна «W» праворуч угорі (пропорції справжнього сузір'я, без підписів)
    {
        const QPointF origin(size.width() * 0.3, size.height() - 230);
        const QPointF w[] = { { 0, 18 }, { 44, 46 }, { 92, 14 }, { 132, 40 }, { 176, 4 } };
        p.setPen(QPen(QColor(200, 210, 255, 14), 1));
        for (int i = 0; i + 1 < 5; ++i)
            p.drawLine(origin + w[i], origin + w[i + 1]);
        p.setPen(Qt::NoPen);
        for (const QPointF &pt : w) {
            p.setBrush(QColor(225, 230, 255, 150));
            p.drawEllipse(origin + pt, 1.3, 1.3);
        }
    }
    return pm;
}

} // namespace

void install(QApplication &app)
{
    const QStringList fonts = {
        "WixMadeforDisplay-Regular", "WixMadeforDisplay-SemiBold", "WixMadeforDisplay-Bold",
        "WixMadeforText-Regular", "WixMadeforText-Medium", "WixMadeforText-SemiBold",
        "FiraMono-Regular", "FiraMono-Medium",
    };
    for (const QString &f : fonts)
        QFontDatabase::addApplicationFont(":/fonts/" + f + ".ttf");

    app.setStyle(QStyleFactory::create("Fusion"));
    app.setFont(sans(14));

    using namespace Color;
    QPalette pal;
    pal.setColor(QPalette::Window, bg);
    pal.setColor(QPalette::WindowText, text);
    pal.setColor(QPalette::Base, surface);
    pal.setColor(QPalette::AlternateBase, surfaceHi);
    pal.setColor(QPalette::Text, text);
    pal.setColor(QPalette::Button, surface);
    pal.setColor(QPalette::ButtonText, text);
    pal.setColor(QPalette::Highlight, accent);
    pal.setColor(QPalette::HighlightedText, QColor("#07080C"));
    pal.setColor(QPalette::ToolTipBase, surfaceHi);
    pal.setColor(QPalette::ToolTipText, text);
    pal.setColor(QPalette::PlaceholderText, faint);
    pal.setColor(QPalette::Link, accentBright);
    pal.setColor(QPalette::Disabled, QPalette::Text, faint);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, faint);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, faint);
    app.setPalette(pal);
    app.setStyleSheet(styleSheet());
}

void styleWindowFrame(QWidget *window)
{
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
    // Windows 11: колір заголовка й тексту; на Windows 10 просто ігнорується
    const COLORREF caption = RGB(Color::bgDeep.red(), Color::bgDeep.green(), Color::bgDeep.blue());
    DwmSetWindowAttribute(hwnd, 35 /* DWMWA_CAPTION_COLOR */, &caption, sizeof(caption));
    const COLORREF text = RGB(Color::textSoft.red(), Color::textSoft.green(), Color::textSoft.blue());
    DwmSetWindowAttribute(hwnd, 36 /* DWMWA_TEXT_COLOR */, &text, sizeof(text));
    const COLORREF border = RGB(Color::line.red(), Color::line.green(), Color::line.blue());
    DwmSetWindowAttribute(hwnd, 34 /* DWMWA_BORDER_COLOR */, &border, sizeof(border));
#else
    Q_UNUSED(window);
#endif
}

QFont display(int px, int weight)
{
    QFont f(QStringLiteral("Wix Madefor Display"));
    f.setPixelSize(px);
    f.setWeight(QFont::Weight(weight));
    return f;
}

QFont sans(int px, int weight)
{
    QFont f(QStringLiteral("Wix Madefor Text"));
    f.setPixelSize(px);
    f.setWeight(QFont::Weight(weight));
    return f;
}

QFont mono(int px, int weight)
{
    QFont f(QStringLiteral("Fira Mono"));
    f.setPixelSize(px);
    f.setWeight(QFont::Weight(weight));
    return f;
}

QString monogram(const QString &name)
{
    for (const QChar ch : name)
        if (ch.isLetterOrNumber())
            return QString(ch).toUpper();
    return QStringLiteral("·");
}

QFont caps(int px)
{
    // як «SPEC SHEET»: моноширинний, жирний, великими літерами з розрядкою
    return sans(px + 4, QFont::Medium);
}

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

QColor profileColor(int profileId)
{
    // холодні «зоряні» відтінки
    static const QColor palette[] = { QColor("#A9B5FF"), QColor("#7FE0B4"), QColor("#FFB98F"),
                                      QColor("#8FD3FF"), QColor("#DDA6FF"), QColor("#F2E48F") };
    return palette[qAbs(profileId) % 6];
}

void paintBackdrop(QPainter &p, const QRect &rect)
{
    static QPixmap cache;
    if (cache.size() != rect.size())
        cache = starfield(rect.size());
    p.drawPixmap(rect.topLeft(), cache);
}

QString roman(int n)
{
    static const char *numerals[] = { "", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X" };
    return n >= 0 && n <= 10 ? QString::fromLatin1(numerals[n]) : QString::number(n);
}

QString plural(qint64 n, const QString &one, const QString &many)
{
    return QString("%1 %2").arg(n).arg(n == 1 ? one : many);
}

QString formatDuration(qint64 secs)
{
    secs = qMax<qint64>(0, secs);
    const qint64 h = secs / 3600, m = (secs % 3600) / 60;
    if (h == 0)
        return QString("%1 min").arg(m);
    return m ? QString("%1 h %2 min").arg(h).arg(m) : QString("%1 h").arg(h);
}

QString humanizeError(const QString &error)
{
    // служба вже відповідає англійською; лише прибираємо крапку в кінці для тостів
    QString text = error.trimmed();
    if (text.endsWith('.'))
        text.chop(1);
    return text;
}

QLabel *label(const QString &text, const QFont &font, const QColor &color, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setFont(font);
    QPalette pal = l->palette();
    pal.setColor(QPalette::WindowText, color);
    l->setPalette(pal);
    return l;
}

} // namespace Theme
