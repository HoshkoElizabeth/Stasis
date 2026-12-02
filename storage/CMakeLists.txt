add_library(stasis_storage STATIC
    Database.h
    Database.cpp
    ProfileRepository.h
    ProfileRepository.cpp
    ScheduleRepository.h
    ScheduleRepository.cpp
    SessionRepository.h
    SessionRepository.cpp
)

target_include_directories(stasis_storage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis_storage PUBLIC stasis_core Qt6::Sql)
