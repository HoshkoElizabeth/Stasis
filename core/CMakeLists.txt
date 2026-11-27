# Ядро: жодного системного коду, лише логіка профілів і сесій
add_library(stasis_core STATIC
    model/Profile.h
    ports/INetworkBlocker.h
    ports/IProcessController.h
    SessionManager.h
    SessionManager.cpp
)

target_include_directories(stasis_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis_core PUBLIC Qt6::Core)
