add_library(stasis_service_lib STATIC
    ServiceController.h
    ServiceController.cpp
)
target_include_directories(stasis_service_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stasis_service_lib PUBLIC stasis_core stasis_storage Qt6::Network)

add_executable(stasis-service
    main.cpp
)

target_link_libraries(stasis-service PRIVATE stasis_service_lib stasis_platform)
stasis_deploy(stasis-service)
