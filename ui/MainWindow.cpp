#include "MainWindow.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Stasis");
    resize(480, 320);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    auto *title = new QLabel("Stasis", central);
    title->setStyleSheet("font-size: 24px; font-weight: 600;");
    auto *info = new QLabel("Каркас інтерфейсу. Тут з'являться профілі, таймер і статистика.\n"
                            "Інтерфейс керуватиме службою, а не системою напряму.",
                            central);
    info->setWordWrap(true);

    layout->addWidget(title);
    layout->addWidget(info);
    layout->addStretch();
    setCentralWidget(central);
}
