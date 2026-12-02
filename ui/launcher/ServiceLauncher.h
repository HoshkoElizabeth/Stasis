#ifndef SERVICELAUNCHER_H
#define SERVICELAUNCHER_H

#include <QString>

// запуск служби з правами адміністратора; у кожної ОС свій спосіб
namespace ServiceLauncher {

QString servicePath();
bool launch(QString *error);

} // namespace ServiceLauncher

#endif // SERVICELAUNCHER_H
