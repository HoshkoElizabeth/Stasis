#include <QCoreApplication>
#include <QTextStream>

#include "PlatformFactory.h"
#include "SessionManager.h"

// Служба Stasis (каркас).
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    auto network = PlatformFactory::createNetworkBlocker();
    auto processes = PlatformFactory::createProcessController();
    SessionManager session(*network, *processes);


    out << "Stasis service, platform: " << PlatformFactory::platformName() << Qt::endl;


    if (network->unblockAll())
        out << "Hosts check: no leftover blocks found." << Qt::endl;
    else
        out << "Warning: hosts check failed (run as administrator?)" << Qt::endl;

    out << "Service skeleton is running. UI connection comes next." << Qt::endl;
    return 0;
}