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
        int scheduleId = -1;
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

signals:
    void entryClicked(int scheduleId);
    // користувач протягнув по порожньому місцю: день, початок і тривалість у хвилинах
    void createRequested(const QDate &day, int startMinute, int durationMinutes);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF dayColumn(int day) const;
    qreal yFor(const QTime &time) const;
    QColor colorFor(int profileId) const;
    const Entry *entryAt(const QPointF &pos) const;
    int dayAt(qreal x) const;
    int minuteAt(qreal y) const;  // кратно 15 хвилинам

    QDate m_monday;
    QDateTime m_now;
    QList<Entry> m_entries;
    int m_firstHour = 7;
    int m_lastHour = 23;
    int m_hoverId = -1;
    bool m_dragging = false;
    int m_dragDay = -1;
    int m_dragStart = 0;
    int m_dragEnd = 0;
    QPointF m_hoverPoint{ -1, -1 };
};

#endif // WEEKPLANNER_H
