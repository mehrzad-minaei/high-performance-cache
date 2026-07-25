# Header-only template library target
add_library(v3_frequency INTERFACE)

target_include_directories(v3_frequency INTERFACE include)

# Build tests if enabled at root
if(BUILD_TESTING)
    add_executable(v3_frequency_tests
        tests/count_min_sketch_test.cpp
        tests/cache_shard_test.cpp
        tests/tiny_lfu_cache_test.cpp
    )
    target_link_libraries(v3_frequency_tests PRIVATE v3_frequency GTest::gtest_main)

    # Register tests with CTest
    gtest_discover_tests(v3_frequency_tests)
endif()