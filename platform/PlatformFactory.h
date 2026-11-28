#ifndef PLATFORMFACTORY_H
#define PLATFORMFACTORY_H

#include <memory>

#include "ports/INetworkBlocker.h"
#include "ports/IProcessController.h"

// Єдине місце, де вирішується, яку реалізацію портів створити.
// Реалізація лежить у windows/PlatformFactory_win.cpp або linux/PlatformFactory_linux.cpp,
// і CMake збирає лише потрібну. Решта програми про ОС не знає.
namespace PlatformFactory {

std::unique_ptr<INetworkBlocker> createNetworkBlocker();
std::unique_ptr<IProcessController> createProcessController();

// Назва платформи для логів і інтерфейсу
const char *platformName();

} // namespace PlatformFactory

#endif // PLATFORMFACTORY_H
