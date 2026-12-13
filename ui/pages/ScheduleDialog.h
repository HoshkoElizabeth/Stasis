#ifndef SCHEDULEDIALOG_H
#define SCHEDULEDIALOG_H

#include <QDialog>
#include <QTimer>

#include "model/Schedule.h"

class AppState;
class QButtonGroup;
class QDateEdit;
class QLabel;
class QPushButton;
class QTimeEdit;
class Toggle;

// створення і редагування запису розкладу
class ScheduleDialog : public QDialog
{
    Q_OBJECT

public:
    ScheduleDialog(AppState *state, const Schedule &schedule, QWidget *parent = nullptr,
                   const QDate &suggestedDate = {});

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setOneTime(bool oneTime);
    void save();
    void remove();

    AppState *m_state;
    Schedule m_schedule;

    QButtonGroup *m_profiles;
    QButtonGroup *m_repeat;
    QWidget *m_daysRow;
    QWidget *m_dateRow;
    QButtonGroup *m_days;
    QDateEdit *m_date;
    QTimeEdit *m_start;
    QTimeEdit *m_duration;
    Toggle *m_strict;
    Toggle *m_enabled;
    QLabel *m_error;
    QPushButton *m_delete;
    bool m_deleteArmed = false;
    QTimer m_disarm;
};

#endif // SCHEDULEDIALOG_H
