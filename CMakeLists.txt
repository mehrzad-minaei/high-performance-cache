cmake_minimum_required(VERSION 3.20)
project(HighPerformanceCache LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Option to toggle building unit tests globally
option(BUILD_TESTING "Build unit tests" ON)

include(FetchContent)

# ------------------------------------------------------------------------------
# 1. Google Test (Unit Testing)
# ------------------------------------------------------------------------------
if(BUILD_TESTING)
    enable_testing()

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    # Ensure compatible runtime library settings on Windows
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Enables gtest_discover_tests() across all subdirectories
    include(GoogleTest)
endif()

# ------------------------------------------------------------------------------
# 2. Google Benchmark (Performance Testing)
# ------------------------------------------------------------------------------
# Disable internal Google Benchmark tests and docs to speed up build time
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    googlebenchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.8.3
)
FetchContent_MakeAvailable(googlebenchmark)

# ------------------------------------------------------------------------------
# 3. Subdirectories
# ------------------------------------------------------------------------------
add_subdirectory(v1_baseline)
add_subdirectory(v2_sharded)
add_subdirectory(v3_frequency)
add_subdirectory(benchmarks)