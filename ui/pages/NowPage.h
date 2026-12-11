#ifndef NOWPAGE_H
#define NOWPAGE_H

#include <QList>
#include <QTimer>

#include "widgets/Book.h"

class AppState;
class DropCap;
class LedgerRow;
class PageHeader;
class ProfileTile;
class QButtonGroup;
class QLabel;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class StasisDial;
class Toggle;

// розділ I: зліва — зміст середовищ або відомість сесії, справа — місяць
class NowPage : public Spread
{
    Q_OBJECT

public:
    explicit NowPage(AppState *state, QWidget *parent = nullptr);

signals:
    void requestPage(int index);

private:
    QWidget *buildChooser();
    QWidget *buildLedger();
    QWidget *buildEmpty();
    QWidget *buildEnterControls();

    void rebuildTiles();
    void refresh();
    void refreshAgenda();
    void updateEnterButton();
    void enter();
    void stop();

    AppState *m_state;
    PageHeader *m_header;
    DropCap *m_intro;
    QStackedWidget *m_leftPanels;
    QStackedWidget *m_rightPanels;
    StasisDial *m_dial;

    // сесія
    class SessionTelemetry *m_telemetry;
    QLabel *m_strictNote;
    QPushButton *m_stop;
    class AppShelf *m_sleeping;

    // вибір
    QVBoxLayout *m_tilesLayout;
    QButtonGroup *m_tiles;
    QList<ProfileTile *> m_tileList;
    class SessionSentence *m_sentence;
    QPushButton *m_enter;
    int m_selectedProfile = -1;

    QTimer m_clock;
};

#endif // NOWPAGE_H
