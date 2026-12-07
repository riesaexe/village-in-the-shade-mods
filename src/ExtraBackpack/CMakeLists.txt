cmake_minimum_required(VERSION 3.20)
project(ExtraBackpack CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Build with a 64-bit (x64) compiler.")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

add_library(ExtraBackpack SHARED
    src/extra_backpack.cpp
)

target_include_directories(ExtraBackpack PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Canopy/sdk
)

if(MSVC)
    target_compile_options(ExtraBackpack PRIVATE /utf-8 /W3)
endif()
