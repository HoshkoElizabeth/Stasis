#include "PlatformFactory.h"
#include "windows/WindowsNetworkBlocker.h"
#include "windows/WindowsProcessController.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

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

bool isElevated()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return false;
    TOKEN_ELEVATION elevation{};
    DWORD size = 0;
    const bool ok = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
    CloseHandle(token);
    return ok && elevation.TokenIsElevated;
}

} // namespace PlatformFactory
