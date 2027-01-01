cmake_minimum_required(VERSION 3.22.1)
project(acode_sdl3_runner LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(BUNDLE_DEMO_SAMPLE "Build built-in multitouch + audio + SDL_GPU sample" ON)

set(SDL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/SDL")
if(NOT EXISTS "${SDL_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "SDL3 source missing at ${SDL_DIR}. Clone release-3.2.8 into external/SDL.")
endif()

# Build real SDL3 shared library with Vulkan (SDL_GPU), AAudio/OpenSL ES, and multitouch
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_GPU ON CACHE BOOL "" FORCE)
set(SDL_VULKAN ON CACHE BOOL "" FORCE)
set(SDL_AUDIO ON CACHE BOOL "" FORCE)

add_subdirectory("${SDL_DIR}" sdl3-build)

# Dynamic loader shim invoked by SDLActivity
add_library(runner_loader SHARED runner_loader.cpp)
target_include_directories(runner_loader PRIVATE "${SDL_DIR}/include")
target_link_libraries(runner_loader PRIVATE SDL3::SDL3 android log dl)

# Built-in C++20 sample so users can immediately verify Audio + Multitouch + SDL_GPU
if(BUNDLE_DEMO_SAMPLE)
    set(SAMPLE_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../../sample_project/src")
    if(EXISTS "${SAMPLE_SRC_DIR}/main.cpp")
        file(GLOB SAMPLE_SOURCES "${SAMPLE_SRC_DIR}/*.cpp")
        add_library(demo_sample SHARED ${SAMPLE_SOURCES})
        target_include_directories(demo_sample PRIVATE "${SAMPLE_SRC_DIR}" "${SDL_DIR}/include")
        target_link_libraries(demo_sample PRIVATE SDL3::SDL3 android log vulkan m)
    endif()
endif()
