cmake_minimum_required(VERSION 3.20)

project(lab03_vector LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(vector INTERFACE)
target_include_directories(vector INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(vector_demo src/main.cpp)
target_link_libraries(vector_demo PRIVATE vector)

option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    enable_testing()

    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(vector_tests tests/test_vector.cpp)
    target_link_libraries(vector_tests PRIVATE vector GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(vector_tests)
endif()
