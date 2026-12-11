#ifndef SCHEDULEPAGE_H
#define SCHEDULEPAGE_H

#include <QDate>
#include <QHash>
#include <QList>

#include "model/Schedule.h"
#include "widgets/Book.h"

class AppState;
class PageHeader;
class QLabel;
class QVBoxLayout;
class WeekPlanner;

// розділ III: зліва правила розкладу, справа широкий календар
class SchedulePage : public Spread
{
    Q_OBJECT

public:
    explicit SchedulePage(AppState *state, QWidget *parent = nullptr);

private:
    void setWeek(const QDate &monday);
    void reload();
    void rebuildRules();
    void edit(const Schedule &schedule, const QDate &suggestedDate = {});
    void setEnabled(Schedule schedule, bool enabled);

    AppState *m_state;
    PageHeader *m_header;
    WeekPlanner *m_planner;
    QVBoxLayout *m_rules;
    QLabel *m_rulesCount;
    QList<QWidget *> m_ruleRows;
    QDate m_monday;
    QHash<int, Schedule> m_schedules;
};

#endif // SCHEDULEPAGE_H
