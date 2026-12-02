#include "ServiceLauncher.h"

#include <QCoreApplication>

namespace ServiceLauncher {

QString servicePath()
{
#ifdef Q_OS_WIN
    return QCoreApplication::applicationDirPath() + "/stasis-service.exe";
#else
    return QCoreApplication::applicationDirPath() + "/stasis-service";
#endif
}

} // namespace ServiceLauncher
