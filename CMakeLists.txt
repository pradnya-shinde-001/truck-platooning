cmake_minimum_required(VERSION 3.24)
project(ESE_Test LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(control
  src/control/safety_monitor.c
  src/control/longitudinal_controller.c)
target_include_directories(control PUBLIC src/control)

enable_testing()
add_executable(control_test
  tests/unit/safety_monitor_test.cpp
  tests/unit/longitudinal_controller_test.cpp)
target_link_libraries(control_test PRIVATE control GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(control_test)
