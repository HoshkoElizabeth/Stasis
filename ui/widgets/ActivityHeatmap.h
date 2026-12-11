#ifndef ACTIVITYHEATMAP_H
#define ACTIVITYHEATMAP_H

#include <QColor>
#include <QDate>
#include <QMap>
#include <QWidget>

// карта активності: стовпчик = тиждень, клітинка = день
class ActivityHeatmap : public QWidget
{
    Q_OBJECT

public:
    explicit ActivityHeatmap(int weeks = 53, QWidget *parent = nullptr);

    void setData(const QMap<QDate, qint64> &secsByDay, const QDate &today = QDate::currentDate());
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    QDate dateAt(const QPoint &pos) const;
    QRect cellRect(int week, int weekday) const;
    QDate firstDay() const;

    int m_weeks;
    QMap<QDate, qint64> m_secs;
    QDate m_today;
    QColor m_levels[5];
    QColor m_text;
};

#endif // ACTIVITYHEATMAP_H
