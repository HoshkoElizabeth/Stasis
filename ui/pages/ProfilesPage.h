#ifndef PROFILESPAGE_H
#define PROFILESPAGE_H

#include <QList>
#include <QTimer>

#include "widgets/Book.h"

class AppState;
class ProfileTile;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

// розділ II: зліва зміст середовищ, справа редактор
class ProfilesPage : public Spread
{
    Q_OBJECT

public:
    explicit ProfilesPage(AppState *state, QWidget *parent = nullptr);

    void startNew();

private:
    void buildEditor();
    void rebuildList();
    void select(int profileId);
    void save();
    void remove();
    void updateLock();

    AppState *m_state;
    QVBoxLayout *m_list;
    QButtonGroup *m_tiles;
    QList<ProfileTile *> m_tileList;
    int m_currentId = -1;

    QLabel *m_editorKicker;
    QLabel *m_editorTitle;
    QLabel *m_lockNote;
    QLineEdit *m_name;
    QPlainTextEdit *m_domains;
    class AppShelf *m_apps;
    QPushButton *m_save;
    QPushButton *m_delete;
    QWidget *m_form;
    bool m_deleteArmed = false;
    QTimer m_disarm;
};

#endif // PROFILESPAGE_H
