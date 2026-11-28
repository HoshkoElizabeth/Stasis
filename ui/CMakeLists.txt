# Інтерфейс (клієнт): звичайні права, лише вікна. З ОС напряму не працює.
add_executable(stasis
    main.cpp
    MainWindow.h
    MainWindow.cpp
)

target_link_libraries(stasis PRIVATE Qt6::Widgets stasis_core)

set_target_properties(stasis PROPERTIES
    WIN32_EXECUTABLE ON
)
