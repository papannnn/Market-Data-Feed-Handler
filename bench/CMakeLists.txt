add_executable(fh_bench
    smoke_bench.cpp
    bookside_bench.cpp
    bookside_latency_bench.cpp)
target_link_libraries(fh_bench PRIVATE feed_handler benchmark::benchmark_main)

add_executable(clock_probe clock_probe.cpp)
