#include "ServiceLauncher.h"

#include <QObject>
#include <QProcess>

namespace ServiceLauncher {

// pkexec (polkit) просить пароль у графічному вікні
bool launch(QString *error)
{
    if (QProcess::startDetached("pkexec", { servicePath() }))
        return true;
    if (error)
        *error = QObject::tr("Не вдалося виконати pkexec. Запустіть службу через sudo.");
    return false;
}

} // namespace ServiceLauncher
