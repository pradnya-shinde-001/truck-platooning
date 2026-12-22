cmake_minimum_required(VERSION 3.16)
project(ESE_Test LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(distance_test distance_test.cpp)
target_link_libraries(distance_test PRIVATE GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(distance_test)
