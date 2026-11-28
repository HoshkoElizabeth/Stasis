#include "PlatformFactory.h"
#include "windows/WindowsNetworkBlocker.h"
#include "windows/WindowsProcessController.h"

namespace PlatformFactory {

std::unique_ptr<INetworkBlocker> createNetworkBlocker()
{
    return std::make_unique<WindowsNetworkBlocker>();
}

std::unique_ptr<IProcessController> createProcessController()
{
    return std::make_unique<WindowsProcessController>();
}

const char *platformName()
{
    return "Windows";
}

} // namespace PlatformFactory
