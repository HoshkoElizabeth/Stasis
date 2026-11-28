#include "PlatformFactory.h"
#include "linux/LinuxNetworkBlocker.h"
#include "linux/LinuxProcessController.h"

namespace PlatformFactory {

std::unique_ptr<INetworkBlocker> createNetworkBlocker()
{
    return std::make_unique<LinuxNetworkBlocker>();
}

std::unique_ptr<IProcessController> createProcessController()
{
    return std::make_unique<LinuxProcessController>();
}

const char *platformName()
{
    return "Linux";
}

} // namespace PlatformFactory
