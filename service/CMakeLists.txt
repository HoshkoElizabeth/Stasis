# Служба (сервер): працює з правами адміністратора, тримає ядро й адаптери
add_executable(stasis-service
    main.cpp
)

target_link_libraries(stasis-service PRIVATE stasis_core stasis_platform)
