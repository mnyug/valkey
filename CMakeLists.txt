cmake_minimum_required(VERSION 3.20)

project(labwork10)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(valkey INTERFACE)

target_include_directories(valkey INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(labwork10
    bin/main.cpp
)

target_link_libraries(labwork10 PRIVATE valkey)

# Tests
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(valkey_tests
    tests/test_string_store.cpp
    tests/test_list_store.cpp
    tests/test_set_store.cpp
    tests/test_geo_store.cpp
    tests/test_common_store.cpp
)

target_link_libraries(valkey_tests PRIVATE valkey GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(valkey_tests)
