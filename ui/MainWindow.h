#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>
#include <QTimer>

class AppState;
class Desk;
class ServiceClient;
class Spread;
class Toast;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void startService();
    void showPage(int index);
    void onConnectionChanged(bool connected);
    void updateHeadNotes();

    ServiceClient *m_client;
    AppState *m_state;
    Desk *m_desk;
    QList<Spread *> m_spreads;
    Toast *m_toast;
    int m_page = 0;
    QTimer m_tick;
};

#endif // MAINWINDOW_H
