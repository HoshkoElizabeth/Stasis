add_executable(tst_hostsfile tst_hostsfile.cpp)
target_link_libraries(tst_hostsfile PRIVATE Qt6::Test stasis_platform)
add_test(NAME tst_hostsfile COMMAND tst_hostsfile)

add_executable(tst_sessionmanager tst_sessionmanager.cpp FakePorts.h)
target_link_libraries(tst_sessionmanager PRIVATE Qt6::Test stasis_core)
add_test(NAME tst_sessionmanager COMMAND tst_sessionmanager)

add_executable(tst_storage tst_storage.cpp)
target_link_libraries(tst_storage PRIVATE Qt6::Test stasis_storage)
add_test(NAME tst_storage COMMAND tst_storage)

add_executable(tst_servicecontroller tst_servicecontroller.cpp FakePorts.h)
target_link_libraries(tst_servicecontroller PRIVATE Qt6::Test stasis_service_lib)
add_test(NAME tst_servicecontroller COMMAND tst_servicecontroller)

add_executable(tst_protocol tst_protocol.cpp)
target_link_libraries(tst_protocol PRIVATE Qt6::Test stasis_core)
add_test(NAME tst_protocol COMMAND tst_protocol)

add_executable(stasis_ticker ticker.cpp)

add_executable(tst_platform tst_platform.cpp)
target_link_libraries(tst_platform PRIVATE Qt6::Test stasis_platform)
add_dependencies(tst_platform stasis_ticker)
add_test(NAME tst_platform COMMAND tst_platform)

add_executable(tst_schedule tst_schedule.cpp)
target_link_libraries(tst_schedule PRIVATE Qt6::Test stasis_core)
add_test(NAME tst_schedule COMMAND tst_schedule)

add_executable(tst_usagestats tst_usagestats.cpp)
target_link_libraries(tst_usagestats PRIVATE Qt6::Test stasis_core)
add_test(NAME tst_usagestats COMMAND tst_usagestats)
