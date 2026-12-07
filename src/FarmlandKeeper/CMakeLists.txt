cmake_minimum_required(VERSION 3.20)
project(FarmlandKeeper CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Build with a 64-bit (x64) compiler.")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

add_library(FarmlandKeeper SHARED
    src/farmland_keeper.cpp
)

target_include_directories(FarmlandKeeper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Canopy/sdk
)

if(MSVC)
    target_compile_options(FarmlandKeeper PRIVATE /utf-8 /W3)
endif()
