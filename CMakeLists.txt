cmake_minimum_required(VERSION 3.28)
project(market_data_feed_handler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FH_WERROR        "Treat warnings as errors"          ON)
option(FH_MARCH_NATIVE  "Compile for the host CPU"          OFF)
option(FH_BUILD_TESTS   "Build unit tests"                  ON)
option(FH_BUILD_BENCH   "Build benchmarks"                  ON)
option(FH_BUILD_APPS    "Build live programs (needs Boost, OpenSSL)" ON)
set(FH_SANITIZER "" CACHE STRING "Sanitizer: '', address, thread")

# ---- Warnings (applied only to our own targets, not third-party deps) ----
add_library(fh_warnings INTERFACE)
target_compile_options(fh_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
    $<$<BOOL:${FH_WERROR}>:-Werror>)

# ---- Global codegen options ----
if(FH_MARCH_NATIVE)
    add_compile_options(-march=native)
endif()

if(FH_SANITIZER STREQUAL "address")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
elseif(FH_SANITIZER STREQUAL "thread")
    # TSan does not model atomic_thread_fence. The Seqlock orders its data with
    # fences, so silence GCC's -Wtsan; the stress test checks the ordering.
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer -Wno-tsan)
    add_link_options(-fsanitize=thread)
elseif(NOT FH_SANITIZER STREQUAL "")
    message(FATAL_ERROR "Unknown FH_SANITIZER='${FH_SANITIZER}'")
endif()

# ---- Order book (venue/protocol independent, header-only) ----
add_library(orderbook INTERFACE)
target_include_directories(orderbook INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(orderbook INTERFACE fh_warnings)

# ---- Binance (SBE wire types + parser, header-only) ----
add_library(binance INTERFACE)
target_include_directories(binance INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(binance INTERFACE fh_warnings orderbook)

# ---- Core library ----
# Header-only for now. When you add .cpp files under src/, change this to
#   add_library(feed_handler STATIC src/foo.cpp ...)
# and switch INTERFACE -> PUBLIC / PRIVATE below.
add_library(feed_handler INTERFACE)
target_include_directories(feed_handler INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(feed_handler INTERFACE fh_warnings orderbook binance)

# ---- Dependencies ----
include(FetchContent)

if(FH_BUILD_TESTS)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.16.0
        GIT_SHALLOW    TRUE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    enable_testing()
    add_subdirectory(tests)
endif()

if(FH_BUILD_BENCH)
    FetchContent_Declare(benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG        v1.9.1
        GIT_SHALLOW    TRUE)
    set(BENCHMARK_ENABLE_TESTING      OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS  OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL      OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(benchmark)
    add_subdirectory(bench)
endif()

if(FH_BUILD_APPS)
    find_package(Boost 1.83 REQUIRED CONFIG)
    find_package(OpenSSL REQUIRED)
    find_package(Threads REQUIRED)
    add_subdirectory(src)
endif()
