#ifndef PLATFORMFACTORY_H
#define PLATFORMFACTORY_H

#include <memory>

#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

// реалізація в windows/ або linux/, CMake бере потрібну
namespace PlatformFactory {

std::unique_ptr<INetworkBlocker> createNetworkBlocker();
std::unique_ptr<IProcessController> createProcessController();

const char *platformName();

// чи має процес права адміністратора (root)
bool isElevated();

} // namespace PlatformFactory

#endif // PLATFORMFACTORY_H
