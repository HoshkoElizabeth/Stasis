set(UI_SOURCES
    main.cpp
    MainWindow.h
    MainWindow.cpp
    ServiceClient.h
    ServiceClient.cpp
    widgets/ActivityHeatmap.h
    widgets/ActivityHeatmap.cpp
    widgets/WeekPlanner.h
    widgets/WeekPlanner.cpp
    launcher/ServiceLauncher.h
    launcher/ServiceLauncher_common.cpp
)

if(WIN32)
    list(APPEND UI_SOURCES launcher/ServiceLauncher_win.cpp)
else()
    list(APPEND UI_SOURCES launcher/ServiceLauncher_linux.cpp)
endif()

add_executable(stasis ${UI_SOURCES})

target_include_directories(stasis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis PRIVATE Qt6::Widgets Qt6::Network stasis_core)

set_target_properties(stasis PROPERTIES
    WIN32_EXECUTABLE ON
)
add_dependencies(stasis stasis-service)
stasis_deploy(stasis)
