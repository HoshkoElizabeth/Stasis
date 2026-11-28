#include <QCoreApplication>
#include <QTextStream>

#include "Database.h"
#include "PlatformFactory.h"
#include "ProfileRepository.h"
#include "SessionManager.h"
#include "SessionRepository.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("Stasis");
    QTextStream out(stdout);

    auto network = PlatformFactory::createNetworkBlocker();
    auto processes = PlatformFactory::createProcessController();
    SessionManager session(*network, *processes);

    out << "Stasis service, platform: " << PlatformFactory::platformName() << Qt::endl;

    // прибрати залишки блокування після збою
    if (network->unblockAll())
        out << "Hosts check: no leftover blocks found." << Qt::endl;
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

    if (profiles.isEmpty())
        out << "No profiles yet: the user creates them in the app." << Qt::endl;

    const int closed = sessions.closeUnfinished();
    if (closed > 0)
        out << "Closed " << closed << " unfinished session(s) after a crash." << Qt::endl;

    out << "Profiles: " << profiles.all().size()
        << ", total focus time: " << sessions.totalFocusSecs() / 60 << " min" << Qt::endl;
    return 0;
}
