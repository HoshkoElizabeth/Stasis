cmake_minimum_required(VERSION 3.19)

project(Stasis VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8)  # кирилиця в рядках
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Network Sql Widgets Test)

enable_testing()

add_subdirectory(core)
add_subdirectory(platform)
add_subdirectory(storage)
add_subdirectory(service)
add_subdirectory(ui)
add_subdirectory(tests)
