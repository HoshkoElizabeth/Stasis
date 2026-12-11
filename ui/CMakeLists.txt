set(UI_SOURCES
    main.cpp
    MainWindow.h
    MainWindow.cpp
    AppState.h
    AppState.cpp
    ServiceClient.h
    ServiceClient.cpp
    theme/Theme.h
    theme/Theme.cpp
    pages/NowPage.h
    pages/NowPage.cpp
    pages/ProfilesPage.h
    pages/ProfilesPage.cpp
    pages/SchedulePage.h
    pages/SchedulePage.cpp
    pages/ScheduleDialog.h
    pages/ScheduleDialog.cpp
    pages/StatsPage.h
    pages/StatsPage.cpp
    pages/OfflinePage.h
    pages/OfflinePage.cpp
    widgets/Elements.h
    widgets/Elements.cpp
    widgets/Book.h
    widgets/AppShelf.h
    widgets/Telemetry.h
    widgets/SessionSentence.h
    widgets/SessionSentence.cpp
    widgets/Telemetry.cpp
    widgets/AppShelf.cpp
    apps/AppCatalog.h
    apps/AppCatalog.cpp
    pages/AppPickerDialog.h
    pages/AppPickerDialog.cpp
    widgets/Book.cpp
    widgets/StasisDial.h
    widgets/StasisDial.cpp
    widgets/ProfileTile.h
    widgets/ProfileTile.cpp
    widgets/ActivityHeatmap.h
    widgets/ActivityHeatmap.cpp
    widgets/WeekPlanner.h
    widgets/WeekPlanner.cpp
    launcher/ServiceLauncher.h
    launcher/ServiceLauncher_common.cpp
    resources/stasis.qrc
)

if(WIN32)
    list(APPEND UI_SOURCES launcher/ServiceLauncher_win.cpp)
else()
    list(APPEND UI_SOURCES launcher/ServiceLauncher_linux.cpp)
endif()

set(CMAKE_AUTORCC ON)

add_executable(stasis ${UI_SOURCES})

target_include_directories(stasis PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis PRIVATE Qt6::Widgets Qt6::Network stasis_core)

if(WIN32)
    # темний заголовок вікна (DwmSetWindowAttribute)
    target_link_libraries(stasis PRIVATE dwmapi)
endif()

set_target_properties(stasis PROPERTIES
    WIN32_EXECUTABLE ON
)
add_dependencies(stasis stasis-service)
stasis_deploy(stasis)
