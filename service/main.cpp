#include <QCoreApplication>
#include <QTextStream>

#include "Database.h"
#include "PlatformFactory.h"
#include "ProfileRepository.h"
#include "ScheduleRepository.h"
#include "ServiceController.h"
#include "SessionManager.h"
#include "SessionRepository.h"
#include "protocol/Protocol.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("Stasis");
    QTextStream out(stdout);

    auto network = PlatformFactory::createNetworkBlocker();
    auto processes = PlatformFactory::createProcessController();
    SessionManager session(*network, *processes);

    out << "Stasis service, platform: " << PlatformFactory::platformName() << Qt::endl;
    if (!PlatformFactory::isElevated())
        out << "Warning: no administrator rights, blocking will not work." << Qt::endl;

    // прибрати залишки блокування після збою
    if (network->unblockAll())
        out << "Hosts check: OK." << Qt::endl;
    else
        out << "Warning: hosts check failed (run as administrator?)" << Qt::endl;

    Database db(Database::defaultPath());
    if (!db.open()) {
        out << "Database error: " << db.lastError() << Qt::endl;
        return 1;
    }
    out << "Database: " << Database::defaultPath() << Qt::endl;

    ProfileRepository profiles(db.connection());
    SessionRepository sessions(db.connection());
    ScheduleRepository schedules(db.connection());

    ServiceController controller(session, profiles, sessions, schedules);
    const QString recovery = controller.recover();
    if (!recovery.isEmpty())
        out << recovery << Qt::endl;
    if (!controller.listen(Protocol::kServerName)) {
        out << "Cannot start server: " << controller.lastError() << Qt::endl;
        return 1;
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &controller,
                     &ServiceController::finishSession);

    out << "Profiles: " << profiles.all().size() << ". Waiting for the app..." << Qt::endl;
    return app.exec();
}
