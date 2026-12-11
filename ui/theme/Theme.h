#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QFont>
#include <QString>

class QApplication;
class QLabel;
class QPainter;
class QRect;
class QWidget;

// космос і мінімалізм: майже чорне небо, світлий текст, один холодний акцент
namespace Theme {

namespace Color {
inline const QColor bg("#06070B");           // нічне небо
inline const QColor bgDeep("#040509");
inline const QColor surface("#0D0F16");      // поля вводу, підкладки
inline const QColor surfaceHi("#141722");
inline const QColor line("#1C1F2B");         // тонкі лінії
inline const QColor text("#E9EAF0");         // основний текст
inline const QColor textSoft("#B8BBC8");
inline const QColor muted("#7D8191");        // другорядний текст
inline const QColor faint("#474B59");        // підказки, вимкнене
inline const QColor accent("#A9B5FF");       // єдиний акцент: блідий барвінок
inline const QColor accentBright("#D7DDFF");
inline const QColor accentDim("#4E5590");
inline const QColor danger("#F07F7F");       // помилки, стоп
inline const QColor ok("#7FE0B4");           // «служба працює»
}

void install(QApplication &app);

// темний заголовок вікна в Windows 10/11 у кольорі тла
void styleWindowFrame(QWidget *window);

QFont display(int px, int weight = QFont::Medium);  // Wix Madefor Display: заголовки, цифри
QFont sans(int px, int weight = QFont::Normal);    // Wix Madefor Text: текст
QFont mono(int px, int weight = QFont::Normal);  // Fira Mono: назви процесів, домени, час у таблицях
QFont caps(int px = 11);  // дрібний підпис (історична назва — більше не великими літерами)
QString monogram(const QString &name);  // перша літера назви для медальйона

QColor withAlpha(QColor c, int alpha);
QColor profileColor(int profileId);

// тло: віньєтка і легке зерно, як у старого паперу
void paintBackdrop(QPainter &p, const QRect &rect);

// римська цифра для розділів
QString roman(int n);

QString plural(qint64 n, const QString &one, const QString &many);  // 1 site, 3 sites
QString formatDuration(qint64 secs);                                // 1 h 24 min

QString humanizeError(const QString &error);

QLabel *label(const QString &text, const QFont &font, const QColor &color, QWidget *parent = nullptr);

} // namespace Theme

#endif // THEME_H
