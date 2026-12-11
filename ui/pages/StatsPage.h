#ifndef STATSPAGE_H
#define STATSPAGE_H

#include "widgets/Book.h"

class ActivityHeatmap;
class AppState;
class QLabel;
class StatTile;
class WeekRhythm;

// розділ IV: зліва підсумки й ритм тижня, справа карта за пів року
class StatsPage : public Spread
{
    Q_OBJECT

public:
    explicit StatsPage(AppState *state, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void reload();

    AppState *m_state;
    StatTile *m_today;
    StatTile *m_week;
    StatTile *m_total;
    StatTile *m_streak;
    ActivityHeatmap *m_heatmap;
    WeekRhythm *m_rhythm;
    QLabel *m_verdict;
};

#endif // STATSPAGE_H
