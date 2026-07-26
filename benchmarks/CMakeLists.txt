add_executable(cache_benchmarks main.cpp)

target_link_libraries(cache_benchmarks
    PRIVATE
        v1_baseline
        v2_sharded
        v3_frequency
        benchmark::benchmark
)