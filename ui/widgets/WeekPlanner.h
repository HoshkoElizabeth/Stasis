#ifndef WEEKPLANNER_H
#define WEEKPLANNER_H

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QWidget>

// тижневий план сесій різних профілів, як у календарі
class WeekPlanner : public QWidget
{
    Q_OBJECT

public:
    struct Entry
    {
        int profileId = -1;
        QString title;   // іконка + назва профілю
        QDateTime start;
        QDateTime end;
        bool strict = false;
        bool oneTime = false;
    };

    explicit WeekPlanner(QWidget *parent = nullptr);

    void setWeek(const QDate &monday, const QList<Entry> &entries,
                 const QDateTime &now = QDateTime::currentDateTime());
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QRectF dayColumn(int day) const;
    qreal yFor(const QTime &time) const;
    QColor colorFor(int profileId) const;

    QDate m_monday;
    QDateTime m_now;
    QList<Entry> m_entries;
    int m_firstHour = 7;
    int m_lastHour = 23;
};

#endif // WEEKPLANNER_H
