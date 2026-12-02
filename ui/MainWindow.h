#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QPushButton;
class ActivityHeatmap;
class ServiceClient;

// тимчасове вікно для перевірки зв'язку зі службою; дизайн буде пізніше
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void startService();
    void loadStats();

    ServiceClient *m_client;
    QLabel *m_status;
    QPushButton *m_start;
    QLabel *m_summary;
    ActivityHeatmap *m_heatmap;
};

#endif // MAINWINDOW_H
