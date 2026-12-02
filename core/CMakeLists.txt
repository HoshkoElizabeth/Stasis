add_library(stasis_core STATIC
    model/Profile.h
    model/Schedule.h
    model/Schedule.cpp
    model/SessionRecord.h
    ports/INetworkBlocker.h
    ports/IProcessController.h
    protocol/Protocol.h
    protocol/Protocol.cpp
    stats/UsageStats.h
    stats/UsageStats.cpp
    SessionManager.h
    SessionManager.cpp
)

target_include_directories(stasis_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis_core PUBLIC Qt6::Core)
