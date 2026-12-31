# SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
# SPDX-License-Identifier: Apache-2.0

include(GoogleTest)

find_package(GTest REQUIRED)

add_executable(melh-common-unit-tests
    unit/common_test.cpp
)
target_link_libraries(melh-common-unit-tests PRIVATE melh::common)
add_test(NAME melh.common.unit COMMAND melh-common-unit-tests)

add_executable(melh-client-unit-tests
    unit/client_test.cpp
)
target_link_libraries(melh-client-unit-tests PRIVATE melh::client)
add_test(NAME melh.client.unit COMMAND melh-client-unit-tests)

add_executable(melh-server-unit-tests
    unit/server_test.cpp
)
target_link_libraries(melh-server-unit-tests PRIVATE melh::server)
add_test(NAME melh.server.unit COMMAND melh-server-unit-tests)

add_executable(melh-threaded-test
    threaded/threaded_test.cpp
)
target_link_libraries(melh-threaded-test
    PRIVATE
        melh::client
        melh::server
        Threads::Threads
        melh::testutil
        melh::common
)
target_include_directories(melh-threaded-test PUBLIC util/ ../include)

# comment this out till it cn complete
# add_test(NAME melh.threaded COMMAND melh-threaded-test)

# test utility- shared stuff
add_library(melh_testutil STATIC
    util/test_util.cpp
)
target_include_directories(melh_testutil PUBLIC util/ ../include)


add_library(melh::testutil ALIAS melh_testutil)

foreach(target IN ITEMS melh-common-unit-tests melh-client-unit-tests melh-server-unit-tests )
    target_link_libraries(${target} PRIVATE GTest::gtest_main melh::testutil melh::common)
    target_include_directories(${target} PUBLIC util/ ../include)
endforeach()

# gtest_discover_tests(hello_test)
