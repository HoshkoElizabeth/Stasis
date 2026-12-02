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

# усі програми в одну папку, щоб UI знаходив службу поруч із собою
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Windows: копіюємо DLL Qt поруч із exe, бо служба після UAC не бачить PATH з Qt Creator
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
endif()

function(stasis_deploy target)
    if(WIN32 AND WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations --verbose 0 "$<TARGET_FILE:${target}>")
    endif()
endfunction()

add_subdirectory(core)
add_subdirectory(platform)
add_subdirectory(storage)
add_subdirectory(service)
add_subdirectory(ui)
add_subdirectory(tests)
