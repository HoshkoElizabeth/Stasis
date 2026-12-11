#include <QApplication>
#include <QLocale>

#include "MainWindow.h"
#include "theme/Theme.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Stasis");
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    Theme::install(app);

    MainWindow window;
    window.show();
    return app.exec();
}
