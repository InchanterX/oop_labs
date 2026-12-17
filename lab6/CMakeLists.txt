cmake_minimum_required(VERSION 3.20)
project(lab06 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "Use GNU GCC: configure with -DCMAKE_CXX_COMPILER=g++")
endif()
add_compile_options(-Wall -Wextra -Wpedantic -g)
if(NOT WIN32)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_library(lab06_lib src/aviation.cpp)
target_include_directories(lab06_lib PUBLIC include)

add_executable(lab06_main src/main.cpp)
target_link_libraries(lab06_main PRIVATE lab06_lib)

add_executable(tests test/aviation_test.cpp)
target_link_libraries(tests PRIVATE lab06_lib GTest::gtest_main)
enable_testing()
add_test(NAME lab06Tests COMMAND tests)
