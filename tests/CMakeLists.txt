add_executable(tst_hostsfile tst_hostsfile.cpp)
target_link_libraries(tst_hostsfile PRIVATE Qt6::Test stasis_platform)
add_test(NAME tst_hostsfile COMMAND tst_hostsfile)

add_executable(tst_sessionmanager tst_sessionmanager.cpp FakePorts.h)
target_link_libraries(tst_sessionmanager PRIVATE Qt6::Test stasis_core)
add_test(NAME tst_sessionmanager COMMAND tst_sessionmanager)

add_executable(tst_storage tst_storage.cpp)
target_link_libraries(tst_storage PRIVATE Qt6::Test stasis_storage)
add_test(NAME tst_storage COMMAND tst_storage)
