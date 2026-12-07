cmake_minimum_required(VERSION 3.20)
project(UnifiedSharedChest CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Build with a 64-bit (x64) compiler.")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

add_library(UnifiedSharedChest SHARED
    src/unified_shared_chest.cpp
)

target_include_directories(UnifiedSharedChest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Canopy/sdk
)

target_link_libraries(UnifiedSharedChest PRIVATE
    d3d11
    dxgi
)

if(MSVC)
    target_compile_options(UnifiedSharedChest PRIVATE /utf-8 /W3)
endif()
