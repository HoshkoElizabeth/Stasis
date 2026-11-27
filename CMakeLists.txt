cmake_minimum_required(VERSION 3.19)

project(Stasis VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets Test)

enable_testing()

# Порядок важливий: спершу ядро, потім платформні адаптери, потім програми
add_subdirectory(core)      # спільна логіка, не залежить від ОС
# add_subdirectory(platform)  # адаптери: Windows або Linux (вибирається при збірці)
# add_subdirectory(service)   # служба з правами адміністратора (сервер)
# add_subdirectory(ui)        # графічний інтерфейс (клієнт)
# add_subdirectory(tests)     # автоматичні тести    # автоматичні тести
