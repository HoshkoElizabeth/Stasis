set(PLATFORM_COMMON
    common/HostsFile.h
    common/HostsFile.cpp
    common/HostsNetworkBlocker.h
    common/HostsNetworkBlocker.cpp
    PlatformFactory.h
)

set(PLATFORM_POSIX
    posix/PosixProcessController.h
    posix/PosixProcessController.cpp
)

if(WIN32)
    set(PLATFORM_SOURCES
        windows/WindowsNetworkBlocker.h
        windows/WindowsNetworkBlocker.cpp
        windows/WindowsProcessController.h
        windows/WindowsProcessController.cpp
        windows/PlatformFactory_win.cpp
    )
elseif(UNIX)
    set(PLATFORM_SOURCES
        ${PLATFORM_POSIX}
        linux/LinuxNetworkBlocker.h
        linux/LinuxNetworkBlocker.cpp
        linux/LinuxProcessController.h
        linux/LinuxProcessController.cpp
        linux/PlatformFactory_linux.cpp
    )
endif()

add_library(stasis_platform STATIC ${PLATFORM_COMMON} ${PLATFORM_SOURCES})

target_include_directories(stasis_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis_platform PUBLIC stasis_core)

if(WIN32)
    target_link_libraries(stasis_platform PUBLIC iphlpapi)  # закриття з'єднань браузера
endif()
